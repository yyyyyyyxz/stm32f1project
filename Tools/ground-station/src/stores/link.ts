import { defineStore } from 'pinia'
import { computed, ref } from 'vue'

export type CarMode = 'home' | 'manual' | 'drive' | 'auto'

export interface Twist {
  vx: number
  vy: number
  wz: number
}

export interface Report extends Twist {
  wheels: number[]
  at: number
}

interface PortHandle {
  port: SerialPort | null
  writer: WritableStreamDefaultWriter<Uint8Array> | null
  reader: ReadableStreamDefaultReader<Uint8Array> | null
  chain: Promise<void>
  line: string
}

function emptyPort(): PortHandle {
  return { port: null, writer: null, reader: null, chain: Promise.resolve(), line: '' }
}

const remotePort = emptyPort()
const visionPort = emptyPort()

function hexByte(value: number) {
  return value.toString(16).toUpperCase().padStart(2, '0')
}

function formatHex(bytes: Uint8Array) {
  return Array.from(bytes, hexByte).join(' ')
}

function chars(text: string) {
  return Array.from(text, (ch) => ch.charCodeAt(0))
}

function stamp() {
  const now = new Date()
  const p = (n: number) => String(n).padStart(2, '0')
  return `${p(now.getHours())}:${p(now.getMinutes())}:${p(now.getSeconds())}`
}

export const useLinkStore = defineStore('link', () => {
  const mode = ref<CarMode>('home')
  const ultra = ref(false)
  const servo = ref(false)
  const camera = ref(false)
  const bt = ref(true)
  const cmdBits = ref(0)
  const reported = ref<Report | null>(null)
  const target = ref<{ x: number; y: number } | null>(null)
  const sense = ref<{ dist: number; angle: number; near: boolean; at: number } | null>(null)
  const visionLock = ref(false)
  const remoteBaud = ref(115200)
  const visionBaud = ref(115200)
  const repeatMs = ref(150)
  const stopOnRelease = ref(true)
  const keyboardOn = ref(true)
  const remoteConnected = ref(false)
  const visionConnected = ref(false)
  const remoteLogs = ref<string[]>([])
  const visionLogs = ref<string[]>([])
  const txRate = ref(0)
  const rxRate = ref(0)
  const heartbeat = ref(false)
  const notice = ref('')
  const stickVx = ref(0)
  const stickVy = ref(0)
  const keys = ref<Record<string, boolean>>({})

  let lastBits = -1
  let lastMotionAt = 0
  let lastVisionAt = 0
  let txWindow = 0
  let rxWindow = 0
  let heartTimer = 0

  const modeName = computed(() => {
    if (mode.value === 'auto') return '自动'
    if (mode.value === 'drive') return '手动'
    return '待命'
  })
  const serialOk = computed(() => window.isSecureContext && !!(navigator as Navigator & { serial?: unknown }).serial)

  function pushLog(list: string[], text: string) {
    list.push(`${stamp()} ${text}`)
    if (list.length > 200) list.splice(0, list.length - 200)
  }

  function flash() {
    heartbeat.value = true
    window.clearTimeout(heartTimer)
    heartTimer = window.setTimeout(() => { heartbeat.value = false }, 180)
  }

  function twistFromBits(bits: number): Twist {
    return {
      vx: ((bits & 8) ? 1 : 0) - ((bits & 4) ? 1 : 0),
      vy: ((bits & 1) ? 1 : 0) - ((bits & 2) ? 1 : 0),
      wz: ((bits & 16) ? 1 : 0) - ((bits & 32) ? 1 : 0),
    }
  }

  function wheelSpeed(sum: number) {
    return Math.max(-100, Math.min(100, sum * 100))
  }

  function wheelsFromTwist(t: Twist) {
    return [
      wheelSpeed(t.vy + t.vx - t.wz),
      wheelSpeed(t.vy - t.vx + t.wz),
      wheelSpeed(t.vy - t.vx - t.wz),
      wheelSpeed(t.vy + t.vx + t.wz),
    ]
  }

  function bitsNow() {
    let bits = 0
    if (stickVy.value > 0 || keys.value.W) bits |= 1
    if (stickVy.value < 0 || keys.value.S) bits |= 2
    if (stickVx.value < 0 || keys.value.A) bits |= 4
    if (stickVx.value > 0 || keys.value.D) bits |= 8
    if (keys.value.Q) bits |= 16
    if (keys.value.E) bits |= 32
    return bits
  }

  function payload(bits: number) {
    const order: [string, number][] = [['W', 1], ['S', 2], ['A', 4], ['D', 8], ['Q', 16], ['E', 32]]
    const found = order.filter((item) => bits & item[1]).map((item) => item[0])
    if (found.length === 1) return { bytes: [found[0].charCodeAt(0)], label: found[0] }
    return { bytes: [0xaa, bits, 0x55], label: `AA ${hexByte(bits)} 55` }
  }

  async function openPort(handle: PortHandle, baud: number, onLine: (line: string) => void, log: (text: string) => void) {
    const serial = (navigator as Navigator & { serial?: { requestPort: () => Promise<SerialPort> } }).serial
    if (!serial) throw new Error('当前浏览器不能打开串口')
    const port = await serial.requestPort()
    await port.open({ baudRate: baud, dataBits: 8, stopBits: 1, parity: 'none', flowControl: 'none' })
    handle.port = port
    handle.writer = port.writable!.getWriter()
    handle.reader = port.readable!.getReader()
    handle.line = ''
    log(`已打开 ${baud} 8N1`)
    void readLoop(handle, onLine, log)
  }

  async function readLoop(handle: PortHandle, onLine: (line: string) => void, log: (text: string) => void) {
    const reader = handle.reader
    if (!reader) return
    try {
      while (true) {
        const result = await reader.read()
        if (result.done) break
        if (!result.value) continue
        rxWindow += result.value.length
        flash()
        for (const byte of result.value) {
          const ch = String.fromCharCode(byte)
          if (ch === '\n') {
            const line = handle.line.replace(/\r$/, '')
            handle.line = ''
            if (line) onLine(line)
          } else if (handle.line.length < 240) {
            handle.line += ch
          } else {
            handle.line = ''
          }
        }
      }
    } catch (err) {
      log(`接收中断 ${err instanceof Error ? err.message : ''}`)
    }
  }

  function write(handle: PortHandle, bytes: Uint8Array, log: (text: string) => void, silent = false) {
    if (!handle.writer) {
      if (!silent) log(`未连接，未发送 ${formatHex(bytes)}`)
      return false
    }
    const copy = new Uint8Array(bytes)
    handle.chain = handle.chain.then(async () => {
      await handle.writer!.write(copy)
      txWindow += copy.length
      if (!silent) log(`TX ${formatHex(copy)}`)
    }).catch((err: unknown) => {
      log(`发送失败 ${err instanceof Error ? err.message : ''}`)
    })
    return true
  }

  async function closePort(handle: PortHandle, log: (text: string) => void) {
    const port = handle.port
    handle.port = null
    try { await handle.reader?.cancel() } catch { /* ignore */ }
    try { handle.writer?.releaseLock() } catch { /* ignore */ }
    handle.reader = null
    handle.writer = null
    try { await port?.close() } catch { /* ignore */ }
    log('已断开')
  }

  let lastSenseLog = ''

  function onRemoteLine(line: string) {
    if (line.startsWith('*')) {
      const parts = line.slice(1).split(',').map(Number)
      const modes: CarMode[] = ['home', 'auto', 'manual', 'drive']
      if (parts.length < 5 || parts.some((n) => !Number.isFinite(n))) return
      sense.value = { dist: parts[0], angle: parts[1], near: parts[2] === 1, at: Date.now() }
      if (parts[3] >= 0 && parts[3] < modes.length) mode.value = modes[parts[3]]
      ultra.value = parts[4] === 1
      if (parts.length > 5) servo.value = parts[5] === 1
      const text = parts[0] < 0 ? '云台超声波没有回波' : `前方 ${parts[0]} cm，云台 ${parts[1]}°${parts[2] === 1 ? '，距离过近' : ''}`
      if (text !== lastSenseLog) {
        lastSenseLog = text
        pushLog(remoteLogs.value, text)
      }
      return
    }
    if (!line.startsWith('#')) return
    const parts = line.slice(1).split(',').map(Number)
    if (parts.length < 7 || parts.some((n) => !Number.isFinite(n))) return
    reported.value = { vx: parts[0], vy: parts[1], wz: parts[2], wheels: parts.slice(3, 7), at: Date.now() }
  }

  async function connectRemote() {
    if (remoteConnected.value) {
      remoteConnected.value = false
      await closePort(remotePort, (text) => pushLog(remoteLogs.value, text))
      return
    }
    try {
      await openPort(remotePort, remoteBaud.value, onRemoteLine, (text) => pushLog(remoteLogs.value, text))
      remoteConnected.value = true
      notice.value = ''
    } catch (err) {
      notice.value = err instanceof Error ? err.message : '车体连接失败'
      pushLog(remoteLogs.value, notice.value)
    }
  }

  async function connectVision() {
    if (visionConnected.value) {
      visionConnected.value = false
      await closePort(visionPort, (text) => pushLog(visionLogs.value, text))
      return
    }
    try {
      await openPort(visionPort, visionBaud.value, () => {}, (text) => pushLog(visionLogs.value, text))
      visionConnected.value = true
      notice.value = ''
    } catch (err) {
      notice.value = err instanceof Error ? err.message : '视觉连接失败'
      pushLog(visionLogs.value, notice.value)
    }
  }

  function leadForDrive() {
    if (mode.value === 'drive') return ''
    if (mode.value === 'home') return 'md'
    if (mode.value === 'manual') return 'd'
    return 'tmd'
  }

  function clearMotion() {
    keys.value = {}
    stickVx.value = 0
    stickVy.value = 0
    cmdBits.value = 0
    lastBits = -1
  }

  function commandMotion(force = false) {
    const bits = bitsNow()
    if (!bits) return
    const changed = bits !== lastBits
    const now = Date.now()
    if (!force && !changed && now - lastMotionAt < repeatMs.value) return
    cmdBits.value = bits
    if (!remotePort.writer) {
      if (changed) {
        lastBits = bits
        pushLog(remoteLogs.value, `未连接，未发送 ${payload(bits).label}`)
      }
      return
    }
    lastMotionAt = now
    lastBits = bits
    const pack = payload(bits)
    const enter = mode.value === 'drive' ? [] : [0x01]
    if (enter.length) mode.value = 'drive'
    write(remotePort, Uint8Array.from(enter.concat(pack.bytes)), (text) => pushLog(remoteLogs.value, text), !changed && !enter.length)
  }

  function releaseMotion() {
    if (bitsNow() !== 0) return
    lastBits = -1
    cmdBits.value = 0
    if (!stopOnRelease.value || mode.value !== 'drive' || !remotePort.writer) return
    write(remotePort, Uint8Array.of(0x58), (text) => pushLog(remoteLogs.value, text))
  }

  function setStick(vx: number, vy: number) {
    stickVx.value = vx
    stickVy.value = vy
    if (bitsNow()) commandMotion(false)
    else releaseMotion()
  }

  function setYaw(yaw: number) {
    const next = { ...keys.value }
    delete next.Q
    delete next.E
    if (yaw < 0) next.Q = true
    if (yaw > 0) next.E = true
    keys.value = next
    if (bitsNow()) commandMotion(false)
    else releaseMotion()
  }

  function setKey(key: string, down: boolean) {
    keys.value = { ...keys.value, [key]: down }
    if (!down && !keys.value[key]) delete keys.value[key]
    if (bitsNow()) commandMotion(true)
    else releaseMotion()
  }

  function setPilot(kind: 'manual' | 'auto') {
    const byte = kind === 'auto' ? 0x02 : 0x01
    const next: CarMode = kind === 'auto' ? 'auto' : 'drive'
    if (!write(remotePort, Uint8Array.of(byte), (line) => pushLog(remoteLogs.value, line))) return
    mode.value = next
    if (kind === 'auto') clearMotion()
  }

  function toggleGuard() {
    if (!write(remotePort, Uint8Array.of(0x04), (line) => pushLog(remoteLogs.value, line))) return
    ultra.value = !ultra.value
  }

  function sendText(text: string, next: CarMode) {
    if (!write(remotePort, Uint8Array.from(chars(text)), (line) => pushLog(remoteLogs.value, line))) return
    mode.value = next
    if (next !== 'drive') clearMotion()
  }

  function go(target: CarMode) {
    const now = mode.value
    if (target === now) return
    let text = ''
    if (target === 'home') text = now === 'drive' ? 'tt' : 't'
    else if (target === 'manual') text = now === 'home' ? 'm' : now === 'auto' ? 'tm' : 't'
    else if (target === 'drive') text = now === 'home' ? 'md' : now === 'manual' ? 'd' : 'tmd'
    else text = now === 'home' ? 'a' : now === 'manual' ? 'ta' : 'tta'
    sendText(text, target)
  }

  function toggle(name: 'ultra' | 'servo' | 'camera' | 'bt') {
    const letter = { ultra: 'c', camera: 'j', bt: 'l', servo: 'D' }[name]
    let lead = ''
    if (mode.value === 'home') lead = 'm'
    else if (mode.value === 'auto') lead = 'tm'
    else if (mode.value === 'drive') lead = 't'
    if (!write(remotePort, Uint8Array.from(chars(lead + letter)), (line) => pushLog(remoteLogs.value, line))) return
    mode.value = 'manual'
    if (name === 'ultra') ultra.value = !ultra.value
    if (name === 'servo') servo.value = !servo.value
    if (name === 'camera') camera.value = !camera.value
    if (name === 'bt') bt.value = !bt.value
    clearMotion()
  }

  function sendTarget(x: number, y: number, force = false) {
    target.value = { x, y }
    const now = Date.now()
    if (!force && now - lastVisionAt < 200) return
    const line = `${x},${y}\n`
    if (!visionPort.writer) {
      if (force) pushLog(visionLogs.value, `未连接，未发送 ${line.trim()}`)
      return
    }
    lastVisionAt = now
    write(visionPort, Uint8Array.from(chars(line)), (text) => pushLog(visionLogs.value, text), !force)
  }

  function align() {
    mode.value = 'home'
    ultra.value = false
    servo.value = false
    camera.value = false
    bt.value = true
    clearMotion()
    pushLog(remoteLogs.value, '本站状态已按上电初始值对齐，没有向车发送')
  }

  function stopNow() {
    clearMotion()
    releaseMotion()
  }

  function zone(x: number, y: number) {
    if (x < 0 || y < 0) return '丢失'
    if (x < 70) return '左转'
    if (x > 90) return '右转'
    return '直行'
  }

  setInterval(() => {
    txRate.value = txWindow
    rxRate.value = rxWindow
    txWindow = 0
    rxWindow = 0
  }, 1000)
  setInterval(() => { if (bitsNow()) commandMotion(false) }, 40)

  return {
    mode, modeName, ultra, servo, camera, bt, cmdBits, reported, target, visionLock,
    remoteBaud, visionBaud, repeatMs, stopOnRelease, keyboardOn,
    remoteConnected, remoteLogs, txRate, rxRate, heartbeat, notice, sense,
    stickVx, stickVy, keys, serialOk,
    connectRemote, commandMotion, releaseMotion, setStick, setKey, setYaw, setPilot, toggleGuard, go, toggle,
    sendTarget, align, stopNow, twistFromBits, wheelsFromTwist, zone, bitsNow,
  }
})

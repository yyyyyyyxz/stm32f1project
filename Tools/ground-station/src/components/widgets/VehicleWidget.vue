<script setup lang="ts">
import { computed, onMounted, onUnmounted, ref } from 'vue'
import { useLinkStore } from '../../stores/link'

const link = useLinkStore()
const canvas = ref<HTMLCanvasElement | null>(null)
let frame = 0

function words(vx: number, vy: number, wz: number) {
  const parts: string[] = []
  if (vy > 0) parts.push('向前')
  if (vy < 0) parts.push('后退')
  if (vx < 0) parts.push('左移')
  if (vx > 0) parts.push('右移')
  if (wz > 0) parts.push('左转')
  if (wz < 0) parts.push('右转')
  return parts.length ? parts.join(' · ') : '静止'
}

const actionText = computed(() => {
  const t = link.twistFromBits(link.cmdBits)
  return words(t.vx, t.vy, t.wz)
})
const feedbackText = computed(() => {
  const t = link.reported
  return t ? words(t.vx, t.vy, t.wz) : '等待小车回应'
})

function paint() {
  const el = canvas.value
  if (!el) return
  const width = el.clientWidth
  const height = el.clientHeight
  if (!width || !height) {
    frame = requestAnimationFrame(paint)
    return
  }
  const ratio = window.devicePixelRatio || 1
  if (el.width !== Math.floor(width * ratio)) {
    el.width = Math.floor(width * ratio)
    el.height = Math.floor(height * ratio)
  }
  const ctx = el.getContext('2d')
  if (!ctx) return
  ctx.setTransform(ratio, 0, 0, ratio, 0, 0)
  ctx.clearRect(0, 0, width, height)
  const pad = 16
  const court = { x: pad, y: pad, w: width - pad * 2, h: height - pad * 2 }
  ctx.fillStyle = '#1f7a45'
  ctx.beginPath()
  ctx.roundRect(court.x, court.y, court.w, court.h, 18)
  ctx.fill()
  ctx.strokeStyle = 'rgba(255,255,255,0.86)'
  ctx.lineWidth = 2
  ctx.strokeRect(court.x + 14, court.y + 14, court.w - 28, court.h - 28)
  ctx.beginPath()
  ctx.moveTo(court.x + 14, court.y + court.h / 2)
  ctx.lineTo(court.x + court.w - 14, court.y + court.h / 2)
  ctx.moveTo(court.x + court.w / 2, court.y + court.h / 2)
  ctx.lineTo(court.x + court.w / 2, court.y + court.h - 14)
  ctx.stroke()
  const cmd = link.twistFromBits(link.cmdBits)
  const fresh = link.reported && Date.now() - link.reported.at < 1200
  const shown = fresh && link.reported ? link.reported : cmd
  const cx = court.x + court.w / 2 + shown.vx * 28
  const cy = court.y + court.h - 58 - shown.vy * 24
  ctx.fillStyle = '#f7faf4'
  ctx.beginPath()
  ctx.roundRect(cx - 28, cy - 18, 56, 40, 12)
  ctx.fill()
  ctx.fillStyle = '#173024'
  ;[[-22, -12], [16, -12], [-22, 8], [16, 8]].forEach(([x, y]) => {
    ctx.fillRect(cx + x, cy + y, 8, 14)
  })
  if (link.target && link.target.x >= 0 && link.target.y >= 0) {
    const bx = court.x + 20 + (link.target.x / 160) * (court.w - 40)
    const by = court.y + 20 + (link.target.y / 120) * (court.h * 0.46)
    ctx.fillStyle = '#d6ef4a'
    ctx.beginPath()
    ctx.arc(bx, by, 9, 0, Math.PI * 2)
    ctx.fill()
    ctx.strokeStyle = 'rgba(23,48,36,0.45)'
    ctx.beginPath()
    ctx.arc(bx, by, 9, -0.6, 0.8)
    ctx.stroke()
  }
  frame = requestAnimationFrame(paint)
}

onMounted(() => { frame = requestAnimationFrame(paint) })
onUnmounted(() => cancelAnimationFrame(frame))
</script>

<template>
  <div class="vehicle">
    <canvas ref="canvas" />
    <div class="chips">
      <div>
        <span>当前动作</span>
        <b>{{ actionText }}</b>
      </div>
      <div>
        <span>小车反馈</span>
        <b v-if="link.reported">{{ feedbackText }}</b>
        <b v-else>等待小车回应</b>
      </div>
    </div>
  </div>
</template>

<style scoped>
canvas { width: 100%; height: 100%; min-height: 520px; display: block; }
.vehicle { height: 100%; }
.chips { display: none; }
</style>

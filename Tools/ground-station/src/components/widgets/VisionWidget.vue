<script setup lang="ts">
import { onMounted, onUnmounted, ref, watch } from 'vue'
import { useLinkStore } from '../../stores/link'

const link = useLinkStore()
const canvas = ref<HTMLCanvasElement | null>(null)
let frame = 0

function paint() {
  const el = canvas.value
  if (el && el.clientWidth) {
    const width = el.clientWidth
    const height = el.clientHeight
    const ratio = window.devicePixelRatio || 1
    if (el.width !== Math.floor(width * ratio)) {
      el.width = Math.floor(width * ratio)
      el.height = Math.floor(height * ratio)
    }
    const ctx = el.getContext('2d')
    if (ctx) {
      ctx.setTransform(ratio, 0, 0, ratio, 0, 0)
      ctx.clearRect(0, 0, width, height)
      ctx.fillStyle = '#1f7a45'
      ctx.beginPath()
      ctx.roundRect(8, 8, width - 16, height - 16, 16)
      ctx.fill()
      ctx.strokeStyle = 'rgba(255,255,255,0.8)'
      ctx.lineWidth = 2
      ctx.strokeRect(20, 20, width - 40, height - 40)
      ctx.beginPath()
      ctx.moveTo(20, height / 2)
      ctx.lineTo(width - 20, height / 2)
      ctx.stroke()
      ctx.fillStyle = 'rgba(255,255,255,0.9)'
      ctx.font = '12px Microsoft YaHei, sans-serif'
      ctx.fillText('向左', 28, 36)
      ctx.fillText('对准', width / 2 - 14, 36)
      ctx.fillText('向右', width - 58, 36)
      if (link.target && link.target.x >= 0) {
        const px = 20 + (link.target.x / 160) * (width - 40)
        const py = 24 + (Math.max(0, link.target.y) / 120) * (height - 48)
        ctx.fillStyle = '#d6ef4a'
        ctx.beginPath()
        ctx.arc(px, py, 11, 0, Math.PI * 2)
        ctx.fill()
        ctx.strokeStyle = 'rgba(23,48,36,0.4)'
        ctx.beginPath()
        ctx.arc(px, py, 11, -0.7, 0.9)
        ctx.stroke()
      }
    }
  }
  frame = requestAnimationFrame(paint)
}

function place(event: PointerEvent) {
  const el = canvas.value
  if (!el) return
  const rect = el.getBoundingClientRect()
  const x = Math.max(0, Math.min(160, Math.round((event.clientX - rect.left) / rect.width * 160)))
  const y = Math.max(0, Math.min(120, Math.round((event.clientY - rect.top) / rect.height * 120)))
  link.sendTarget(x, y, true)
}

onMounted(() => { frame = requestAnimationFrame(paint) })
onUnmounted(() => cancelAnimationFrame(frame))
watch(() => link.target, () => paint())
</script>

<template>
  <div>
    <canvas ref="canvas" @pointerdown="place" />
    <p class="line">
      {{ link.target ? (link.target.x < 0 ? '没看到球' : `${link.zone(link.target.x, link.target.y)}`) : '点一下球场，标出球的位置' }}
    </p>
    <div class="row">
      <button @click="link.sendTarget(40, 80, true)">偏左</button>
      <button @click="link.sendTarget(80, 80, true)">正中</button>
      <button @click="link.sendTarget(120, 80, true)">偏右</button>
      <button @click="link.sendTarget(-1, -1, true)">没看到球</button>
      <label><input v-model="link.visionLock" type="checkbox" /> 持续告诉小车</label>
    </div>
  </div>
</template>

<style scoped>
canvas { width: 100%; height: 180px; display: block; border-radius: 16px; touch-action: none; }
.line { margin: 10px 0; font-size: 15px; font-weight: 650; }
.row { display: flex; flex-wrap: wrap; gap: 8px; align-items: center; }
button, label { border: 1px solid var(--border-color); background: var(--bg-secondary); border-radius: 999px; padding: 7px 12px; cursor: pointer; }
label { display: flex; gap: 6px; align-items: center; }
</style>

<script setup lang="ts">
import { ref } from 'vue'
import { useLinkStore } from '../../stores/link'

const link = useLinkStore()
const moveStick = ref<HTMLElement | null>(null)
const yawStick = ref<HTMLElement | null>(null)
const moveKnob = ref({ x: 0, y: 0 })
const yawKnob = ref({ x: 0, y: 0 })

function axis(delta: number, limit: number) {
  const n = delta / limit
  if (Math.abs(n) < 0.28) return 0
  return n > 0 ? 1 : -1
}

function place(event: PointerEvent, el: HTMLElement, kind: 'move' | 'yaw') {
  const rect = el.getBoundingClientRect()
  const dx = event.clientX - (rect.left + rect.width / 2)
  const dy = event.clientY - (rect.top + rect.height / 2)
  const limit = Math.max(20, rect.width / 2 - 28)
  const x = Math.max(-limit, Math.min(limit, dx))
  const y = Math.max(-limit, Math.min(limit, dy))
  if (kind === 'move') {
    moveKnob.value = { x, y }
    link.setStick(axis(dx, limit), -axis(dy, limit))
    return
  }
  yawKnob.value = { x, y: 0 }
  link.setYaw(axis(dx, limit))
}

function down(event: PointerEvent, kind: 'move' | 'yaw') {
  const el = event.currentTarget as HTMLElement
  el.setPointerCapture(event.pointerId)
  place(event, el, kind)
}

function move(event: PointerEvent, kind: 'move' | 'yaw') {
  const el = event.currentTarget as HTMLElement
  if (!el.hasPointerCapture(event.pointerId)) return
  place(event, el, kind)
}

function up(kind: 'move' | 'yaw') {
  if (kind === 'move') {
    moveKnob.value = { x: 0, y: 0 }
    link.setStick(0, 0)
    return
  }
  yawKnob.value = { x: 0, y: 0 }
  link.setYaw(0)
}
</script>

<template>
  <div class="sticks">
    <div class="stick-box">
      <div
        ref="yawStick"
        class="stick"
        @pointerdown="down($event, 'yaw')"
        @pointermove="move($event, 'yaw')"
        @pointerup="up('yaw')"
        @pointercancel="up('yaw')"
      >
        <div class="knob" :style="{ transform: `translate(${yawKnob.x}px, 0px)` }" />
      </div>
      <span>转向</span>
    </div>
    <div class="stick-box">
      <div
        ref="moveStick"
        class="stick"
        @pointerdown="down($event, 'move')"
        @pointermove="move($event, 'move')"
        @pointerup="up('move')"
        @pointercancel="up('move')"
      >
        <div class="knob" :style="{ transform: `translate(${moveKnob.x}px, ${moveKnob.y}px)` }" />
      </div>
      <span>移动</span>
    </div>
  </div>
</template>

<style scoped>
.sticks { display: flex; justify-content: space-between; gap: 24px; pointer-events: none; }
.stick-box { display: flex; flex-direction: column; align-items: center; gap: 8px; pointer-events: auto; }
.stick-box span { color: white; font-size: 13px; text-shadow: 0 1px 4px rgba(0,0,0,0.45); }
.stick {
  width: 148px; height: 148px; border-radius: 50%;
  background: rgba(255,255,255,0.22);
  border: 1px solid rgba(255,255,255,0.45);
  backdrop-filter: blur(8px);
  position: relative; touch-action: none;
}
.knob {
  position: absolute; left: calc(50% - 26px); top: calc(50% - 26px);
  width: 52px; height: 52px; border-radius: 50%;
  background: radial-gradient(circle at 35% 35%, #f4ffb0, var(--ball) 46%, #b6d23a);
  box-shadow: 0 8px 16px rgba(0,0,0,0.25);
}
</style>

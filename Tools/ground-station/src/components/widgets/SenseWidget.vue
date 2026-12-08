<script setup lang="ts">
import { computed, onMounted, onUnmounted, ref } from 'vue'
import { useLinkStore } from '../../stores/link'

const link = useLinkStore()
const now = ref(Date.now())
let timer = 0
onMounted(() => { timer = window.setInterval(() => { now.value = Date.now() }, 500) })
onUnmounted(() => window.clearInterval(timer))
const fresh = computed(() => !!link.sense && now.value - link.sense.at < 1500)
const dist = computed(() => (fresh.value && link.sense ? link.sense.dist : null))
const angle = computed(() => (fresh.value && link.sense ? link.sense.angle : 90))
const near = computed(() => fresh.value && !!link.sense?.near)
const width = computed(() => {
  if (dist.value == null || dist.value < 0) return 0
  return Math.max(6, Math.min(100, (dist.value / 200) * 100))
})
</script>

<template>
  <div class="sense" :class="{ near }">
    <div class="distance">
      <span>云台前方</span>
      <strong>{{ dist == null ? '—' : dist < 0 ? '无回波' : dist }}</strong>
      <small>{{ dist != null && dist >= 0 ? '厘米' : '等待主控板' }}</small>
    </div>
    <div class="bar">
      <i :style="{ width: width + '%' }" />
      <em />
    </div>
    <p class="state">{{ near ? '太近了，避障会停住前进' : '前方可以继续靠近' }}</p>
    <div class="gimbal">
      <div class="dial">
        <b :style="{ transform: `rotate(${angle - 90}deg)` }" />
      </div>
      <div>
        <span>云台角度</span>
        <strong>{{ angle }}°</strong>
        <small>超声波跟着云台一起转</small>
      </div>
    </div>
  </div>
</template>

<style scoped>
.sense { display: flex; flex-direction: column; gap: 12px; }
.distance { display: flex; align-items: baseline; gap: 8px; }
.distance span, .gimbal span, small { color: var(--text-muted); font-size: 12px; }
.distance strong { font-size: 56px; line-height: 0.9; letter-spacing: -0.05em; }
.bar {
  position: relative;
  height: 10px;
  border-radius: 999px;
  background: var(--bg-secondary);
  overflow: hidden;
}
.bar i {
  display: block;
  height: 100%;
  border-radius: inherit;
  background: var(--court);
}
.bar em {
  position: absolute;
  left: 30%;
  top: 0;
  bottom: 0;
  width: 2px;
  background: #d4534a;
}
.near .distance strong, .near .state { color: #a33b32; }
.near .bar i { background: #d4534a; }
.state { font-size: 15px; font-weight: 650; }
.gimbal { display: flex; align-items: center; gap: 14px; }
.dial {
  width: 72px;
  height: 72px;
  border-radius: 50%;
  background:
    conic-gradient(from 200deg, transparent 0 40deg, rgba(31,122,69,0.18) 40deg 140deg, transparent 140deg);
  display: flex;
  align-items: center;
  justify-content: center;
  position: relative;
}
.dial b {
  width: 4px;
  height: 28px;
  border-radius: 4px;
  background: var(--court);
  transform-origin: center bottom;
  margin-bottom: 22px;
}
.gimbal strong { display: block; font-size: 22px; }
.gimbal small { display: block; }
</style>

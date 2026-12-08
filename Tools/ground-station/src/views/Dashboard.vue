<script setup lang="ts">
import VehicleWidget from '../components/widgets/VehicleWidget.vue'
import ControlWidget from '../components/widgets/ControlWidget.vue'
import { useLinkStore } from '../stores/link'

const link = useLinkStore()
</script>

<template>
  <div class="hud">
    <VehicleWidget />
    <div class="top">
      <div class="switch">
        <button :class="{ on: link.mode === 'drive' }" @click="link.setPilot('manual')">手动</button>
        <button :class="{ on: link.mode === 'auto' }" @click="link.setPilot('auto')">自动</button>
      </div>
      <button class="avoid" :class="{ on: link.ultra }" @click="link.toggleGuard()">
        {{ link.ultra ? '避障开' : '避障关' }}
      </button>
    </div>
    <div class="telemetry">
      <div>
        <span>前方</span>
        <strong>{{ link.sense && link.sense.dist >= 0 ? link.sense.dist : '—' }}</strong>
        <small>cm</small>
      </div>
      <div>
        <span>云台</span>
        <strong>{{ link.sense ? link.sense.angle : '—' }}</strong>
        <small>°</small>
      </div>
      <p :class="{ warn: link.sense?.near }">
        {{ link.sense?.near ? '太近，避障会停住前进' : '超声波在云台上，跟着云台看前方' }}
      </p>
    </div>
    <ControlWidget class="controls" />
  </div>
</template>

<style scoped>
.hud {
  position: relative;
  height: 100%;
  min-height: 520px;
  overflow: hidden;
  background: #123c28;
}
.top, .telemetry, .controls { position: absolute; z-index: 2; }
.top {
  top: 16px;
  left: 16px;
  right: 16px;
  display: flex;
  justify-content: space-between;
  align-items: center;
}
.switch { display: flex; padding: 4px; border-radius: 999px; background: rgba(255,255,255,0.16); backdrop-filter: blur(8px); }
.switch button, .avoid {
  border: none;
  background: transparent;
  color: white;
  border-radius: 999px;
  padding: 8px 16px;
  cursor: pointer;
}
.switch button.on, .avoid.on { background: var(--ball); color: #173024; font-weight: 700; }
.telemetry {
  top: 72px;
  left: 16px;
  color: white;
  text-shadow: 0 1px 6px rgba(0,0,0,0.35);
}
.telemetry div { display: flex; align-items: baseline; gap: 6px; }
.telemetry span, .telemetry small { opacity: 0.8; font-size: 13px; }
.telemetry strong { font-size: 42px; letter-spacing: -0.04em; }
.telemetry p { margin-top: 4px; font-size: 13px; }
.telemetry .warn { color: #ffd0cc; font-weight: 700; }
.controls { left: 20px; right: 20px; bottom: 18px; }
</style>

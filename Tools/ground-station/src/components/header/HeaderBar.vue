<script setup lang="ts">
import { computed } from 'vue'
import { useLinkStore } from '../../stores/link'
import { useThemeStore } from '../../stores/theme'

const link = useLinkStore()
const theme = useThemeStore()

const distText = computed(() => {
  if (!link.sense || Date.now() - link.sense.at > 1500) return link.remoteConnected ? '正在读取云台超声波' : '只连接主控板'
  if (link.sense.dist < 0) return '超声波没有回波'
  return link.sense.near ? `前方 ${link.sense.dist} cm，请避让` : `前方 ${link.sense.dist} cm`
})
</script>

<template>
  <header class="bar">
    <div class="brand">
      <div class="mark" aria-hidden="true">
        <span class="seam" />
      </div>
      <div>
        <h1>智能网球小车</h1>
        <p>跟着球走，把训练留给球场</p>
      </div>
    </div>
    <div class="tools">
      <button class="pill" @click="link.connectRemote()">
        <i :class="{ on: link.remoteConnected }" />
        <span>
          <b>主控板</b>
          <small>{{ link.remoteConnected ? '已连接' : '点击连接' }}</small>
        </span>
      </button>
      <div class="status">
        <strong>{{ link.modeName }}</strong>
        <span>{{ distText }}</span>
      </div>
      <button class="ghost" @click="theme.toggleTheme()">{{ theme.theme === 'light' ? '夜间' : '日间' }}</button>
    </div>
  </header>
</template>

<style scoped lang="scss">
@use '../../styles/variables' as *;

.bar {
  height: $header-height;
  display: flex;
  align-items: center;
  justify-content: space-between;
  gap: 16px;
  padding: 0 20px 0 8px;
  background: var(--color-header-bg);
  border-bottom: 1px solid var(--border-color);
  backdrop-filter: blur(16px);
}
.brand { display: flex; align-items: center; gap: 12px; min-width: 0; }
.mark {
  width: 42px;
  height: 42px;
  margin-left: 12px;
  border-radius: 50%;
  background: radial-gradient(circle at 35% 35%, #f4ffb0, var(--ball) 42%, #b6d23a);
  box-shadow: inset -6px -8px 0 rgba(20, 108, 67, 0.08), 0 8px 16px rgba(20, 108, 67, 0.12);
  position: relative;
  flex-shrink: 0;
}
.seam {
  position: absolute;
  inset: 8px 6px;
  border: 1.5px solid rgba(23, 48, 36, 0.45);
  border-radius: 50% 40% 50% 45%;
  transform: rotate(-24deg);
}
h1 { font-size: 18px; line-height: 1.15; letter-spacing: -0.02em; white-space: nowrap; }
p { margin-top: 3px; color: var(--text-muted); font-size: 12px; white-space: nowrap; }
.tools { display: flex; align-items: center; gap: 10px; }
.pill, .ghost {
  border: 1px solid var(--border-color);
  background: var(--bg-primary);
  border-radius: 999px;
  cursor: pointer;
}
.pill {
  display: flex;
  align-items: center;
  gap: 8px;
  padding: 6px 12px 6px 8px;
  b { display: block; font-size: 13px; }
  small { color: var(--text-muted); font-size: 11px; }
}
.pill i, .status {
  display: block;
}
.pill i {
  width: 8px;
  height: 8px;
  border-radius: 50%;
  background: #d4534a;
}
.pill i.on { background: var(--court); box-shadow: 0 0 0 4px rgba(31, 122, 69, 0.15); }
.status {
  padding: 0 8px;
  strong { display: block; font-size: 14px; }
  span { color: var(--text-muted); font-size: 12px; }
}
.ghost { padding: 8px 12px; }
</style>

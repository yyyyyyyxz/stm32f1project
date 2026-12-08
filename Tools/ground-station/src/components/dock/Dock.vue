<script setup lang="ts">
import { useWidgetStore } from '../../stores/widgets'

const store = useWidgetStore()

function fullscreen() {
  if (document.fullscreenElement) document.exitFullscreen()
  else document.documentElement.requestFullscreen()
}
</script>

<template>
  <div class="dock">
    <div class="dock__bar">
      <button v-for="item in store.widgets.filter((w) => !w.open)" :key="item.id" class="dock__item" @click="store.openWidget(item.id)">
        {{ item.title.slice(0, 1) }}
        <span class="dock__tooltip">{{ item.title }}</span>
      </button>
      <button class="dock__item" @click="fullscreen">
        全
        <span class="dock__tooltip">全屏</span>
      </button>
    </div>
  </div>
</template>

<style scoped lang="scss">
.dock {
  position: absolute;
  bottom: 16px;
  left: 50%;
  transform: translateX(-50%);
  z-index: 9999;
  &__bar {
    display: flex;
    gap: 4px;
    padding: 4px 8px;
    background: var(--color-dock-bg);
    backdrop-filter: blur(2px);
    border: 1px solid var(--color-dock-border);
    border-radius: 10px;
  }
  &__item {
    position: relative;
    width: 36px;
    height: 36px;
    border: none;
    background: transparent;
    border-radius: 8px;
    cursor: pointer;
    color: var(--text-primary);
    &:hover { background: var(--hover-bg); color: var(--color-primary); transform: scale(1.12); }
    &:hover .dock__tooltip { opacity: 1; }
  }
  &__tooltip {
    position: absolute;
    bottom: calc(100% + 8px);
    left: 50%;
    transform: translateX(-50%);
    background: var(--text-primary);
    color: var(--color-bg);
    font-size: 12px;
    padding: 4px 8px;
    border-radius: 4px;
    opacity: 0;
    pointer-events: none;
    white-space: nowrap;
  }
}
</style>

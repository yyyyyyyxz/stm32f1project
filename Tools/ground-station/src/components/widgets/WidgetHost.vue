<script setup lang="ts">
import { onMounted, ref } from 'vue'
import { useWidgetStore, type WidgetState } from '../../stores/widgets'

const props = defineProps<{ widget: WidgetState }>()
const store = useWidgetStore()
const dragging = ref(false)
const offset = ref({ x: 0, y: 0 })

onMounted(() => {
  const board = document.querySelector('.dashboard') as HTMLElement | null
  if (!board) return
  const x = Math.max(8, Math.min(props.widget.x, board.clientWidth - 80))
  const y = Math.max(8, Math.min(props.widget.y, board.clientHeight - 48))
  store.updatePosition(props.widget.id, x, y)
})

function onDragStart(event: MouseEvent) {
  dragging.value = true
  const board = (event.currentTarget as HTMLElement).parentElement!.parentElement!
  const rect = board.getBoundingClientRect()
  offset.value = {
    x: event.clientX - rect.left - props.widget.x,
    y: event.clientY - rect.top - props.widget.y,
  }
  store.bringToFront(props.widget.id)
  const move = (ev: MouseEvent) => {
    if (!dragging.value) return
    const box = board.getBoundingClientRect()
    const x = Math.max(8, Math.min(ev.clientX - box.left - offset.value.x, box.width - props.widget.width - 8))
    const y = Math.max(8, Math.min(ev.clientY - box.top - offset.value.y, box.height - 40))
    store.updatePosition(props.widget.id, x, y)
  }
  const up = () => {
    dragging.value = false
    document.removeEventListener('mousemove', move)
    document.removeEventListener('mouseup', up)
  }
  document.addEventListener('mousemove', move)
  document.addEventListener('mouseup', up)
}

function onResize(event: MouseEvent) {
  event.stopPropagation()
  const startX = event.clientX
  const startY = event.clientY
  const startW = props.widget.width
  const startH = props.widget.height
  const move = (ev: MouseEvent) => {
    store.updateSize(
      props.widget.id,
      Math.max(280, startW + ev.clientX - startX),
      Math.max(220, startH + ev.clientY - startY),
    )
  }
  const up = () => {
    document.removeEventListener('mousemove', move)
    document.removeEventListener('mouseup', up)
  }
  document.addEventListener('mousemove', move)
  document.addEventListener('mouseup', up)
}

function close() {
  store.closeWidget(props.widget.id)
  window.setTimeout(() => store.finishClose(props.widget.id), 250)
}
</script>

<template>
  <div
    class="widget-host"
    :class="{ 'widget-host--closing': widget.closing }"
    :style="{ left: widget.x + 'px', top: widget.y + 'px', width: widget.width + 'px', height: widget.height + 'px', zIndex: widget.zIndex }"
    @mousedown="store.bringToFront(widget.id)"
  >
    <div class="widget-host__titlebar" @mousedown="onDragStart">
      <span>{{ widget.title }}</span>
      <button @mousedown.stop @click="close">×</button>
    </div>
    <div class="widget-host__body">
      <slot />
    </div>
    <div class="widget-host__resize" @mousedown="onResize" />
  </div>
</template>

<style scoped lang="scss">
@use '../../styles/variables' as *;

.widget-host {
  position: absolute;
  background: var(--color-widget-bg);
  border-radius: 6px;
  border: 1px solid var(--border-color);
  box-shadow: 0 0 16px var(--glow-color);
  display: flex;
  flex-direction: column;
  overflow: hidden;
  user-select: none;
  animation: widget-enter 0.35s cubic-bezier(0.34, 1.56, 0.64, 1);

  &--closing { animation: widget-exit 0.25s ease forwards; }
  &__titlebar {
    height: $widget-title-height;
    background: var(--color-widget-titlebar);
    display: flex;
    align-items: center;
    padding: 0 8px 0 12px;
    cursor: move;
    border-bottom: 1px solid var(--border-color);
    span { flex: 1; font-size: 13px; font-weight: 500; }
    button {
      width: 22px; height: 22px; border: none; background: transparent;
      color: var(--text-secondary); border-radius: 4px; cursor: pointer;
      &:hover { background: var(--color-primary); color: #fff; }
    }
  }
  &__body { flex: 1; overflow: auto; padding: 12px; }
  &__resize {
    position: absolute; right: 0; bottom: 0; width: 16px; height: 16px; cursor: nwse-resize;
  }
}

@keyframes widget-enter { from { transform: scale(0.4); opacity: 0; } }
@keyframes widget-exit { to { transform: scale(0.4); opacity: 0; } }
</style>

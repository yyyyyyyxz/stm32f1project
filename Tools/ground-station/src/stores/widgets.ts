import { defineStore } from 'pinia'
import { ref, watch } from 'vue'

export interface WidgetState {
  id: string
  title: string
  open: boolean
  closing: boolean
  x: number
  y: number
  width: number
  height: number
  zIndex: number
}

const KEY = 'mecanum-gcs-widgets'

const defaults: Omit<WidgetState, 'zIndex' | 'closing'>[] = [
  { id: 'vehicle', title: '车辆', open: true, x: 16, y: 16, width: 420, height: 460 },
  { id: 'control', title: '操纵', open: true, x: 452, y: 16, width: 440, height: 500 },
  { id: 'vision', title: '视觉', open: true, x: 908, y: 16, width: 420, height: 500 },
]

function load(): WidgetState[] {
  const saved = new Map<string, Partial<WidgetState>>()
  try {
    const raw = localStorage.getItem(KEY)
    if (raw) {
      const list = JSON.parse(raw) as Partial<WidgetState>[]
      for (const item of list) if (item.id) saved.set(item.id, item)
    }
  } catch { /* ignore */ }
  return defaults.map((item) => ({ ...item, ...saved.get(item.id), zIndex: 1, closing: false }))
}

export const useWidgetStore = defineStore('widgets', () => {
  const widgets = ref<WidgetState[]>(load())
  let nextZ = 10

  watch(widgets, (list) => {
    localStorage.setItem(KEY, JSON.stringify(list.map(({ id, open, x, y, width, height }) => ({ id, open, x, y, width, height }))))
  }, { deep: true })

  function find(id: string) {
    return widgets.value.find((item) => item.id === id)
  }

  function openWidget(id: string) {
    const widget = find(id)
    if (!widget) return
    widget.open = true
    widget.closing = false
    widget.zIndex = nextZ++
  }

  function closeWidget(id: string) {
    const widget = find(id)
    if (widget) widget.closing = true
  }

  function finishClose(id: string) {
    const widget = find(id)
    if (!widget) return
    widget.open = false
    widget.closing = false
  }

  function bringToFront(id: string) {
    const widget = find(id)
    if (widget) widget.zIndex = nextZ++
  }

  function updatePosition(id: string, x: number, y: number) {
    const widget = find(id)
    if (!widget) return
    widget.x = x
    widget.y = y
  }

  function updateSize(id: string, width: number, height: number) {
    const widget = find(id)
    if (!widget) return
    widget.width = width
    widget.height = height
  }

  return { widgets, openWidget, closeWidget, finishClose, bringToFront, updatePosition, updateSize }
})

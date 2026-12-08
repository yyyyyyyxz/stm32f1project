<script setup lang="ts">
import { onMounted, onUnmounted } from 'vue'
import HeaderBar from '../components/header/HeaderBar.vue'
import SideNav from '../components/sidebar/SideNav.vue'
import { useLinkStore } from '../stores/link'

const link = useLinkStore()

function typing(target: EventTarget | null) {
  const el = target as HTMLElement | null
  if (!el) return false
  const tag = el.tagName
  return tag === 'INPUT' || tag === 'TEXTAREA' || tag === 'SELECT'
}

function onKeyDown(event: KeyboardEvent) {
  if (!link.keyboardOn || typing(event.target) || event.repeat) return
  const key = event.key.toUpperCase()
  if (key === 'X' || event.code === 'Space') {
    event.preventDefault()
    link.stopNow()
    return
  }
  if (!['W', 'A', 'S', 'D', 'Q', 'E'].includes(key)) return
  event.preventDefault()
  link.setKey(key, true)
}

function onKeyUp(event: KeyboardEvent) {
  const key = event.key.toUpperCase()
  if (!link.keys[key]) return
  link.setKey(key, false)
}

onMounted(() => {
  window.addEventListener('keydown', onKeyDown)
  window.addEventListener('keyup', onKeyUp)
  window.addEventListener('blur', () => link.stopNow())
})

onUnmounted(() => {
  window.removeEventListener('keydown', onKeyDown)
  window.removeEventListener('keyup', onKeyUp)
})
</script>

<template>
  <div class="main-layout">
    <HeaderBar />
    <div class="main-layout__body">
      <SideNav />
      <main class="main-layout__content">
        <router-view />
      </main>
    </div>
  </div>
</template>

<style scoped lang="scss">
.main-layout {
  display: flex;
  flex-direction: column;
  width: 100%;
  height: 100%;

  &__body {
    flex: 1;
    display: flex;
    overflow: hidden;
  }

  &__content {
    flex: 1;
    overflow: auto;
    position: relative;
  }
}
</style>

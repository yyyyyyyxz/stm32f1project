<script setup lang="ts">
import { useLinkStore } from '../stores/link'

const link = useLinkStore()
</script>

<template>
  <div class="page">
    <h2>运行记录</h2>
    <section>
      <h3>主控板</h3>
      <div class="log">
        <div v-for="(line, index) in link.remoteLogs" :key="index">{{ line }}</div>
        <div v-if="link.remoteLogs.length === 0" class="empty">连上主控板后，距离和云台角度变化会记在这里</div>
      </div>
    </section>
  </div>
</template>

<style scoped>
.page { padding: 20px; height: 100%; display: flex; flex-direction: column; }
h2 { font-size: 18px; margin-bottom: 12px; }
section { display: flex; flex-direction: column; min-height: 0; flex: 1; }
h3 { font-size: 14px; color: var(--text-secondary); margin-bottom: 8px; }
.log {
  flex: 1;
  overflow: auto;
  background: var(--log-terminal-bg);
  border: 1px solid var(--border-color);
  border-radius: 8px;
  padding: 10px;
  font: 12px/1.5 Consolas, monospace;
}
.empty { color: var(--text-muted); }
</style>

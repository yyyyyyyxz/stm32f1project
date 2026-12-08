<script setup lang="ts">
import { useLinkStore } from '../stores/link'

const link = useLinkStore()
</script>

<template>
  <div class="page">
    <h2>连接小车</h2>
    <p v-if="!link.serialOk" class="warn">请用 Chrome 或 Edge 打开 http://localhost:5173 。直接打开文件不能使用串口。</p>
    <label>主控板波特率
      <select v-model.number="link.remoteBaud" :disabled="link.remoteConnected">
        <option :value="115200">115200</option>
        <option :value="9600">9600</option>
      </select>
    </label>
    <label>方向重发
      <input v-model.number="link.repeatMs" type="number" min="50" max="2000" /> ms
    </label>
    <label class="check"><input v-model="link.stopOnRelease" type="checkbox" /> 松开后发送停车 X</label>
    <label class="check"><input v-model="link.keyboardOn" type="checkbox" /> 启用键盘</label>
    <button @click="link.align()">按上电状态对齐</button>
    <p>体验端只连接主控板：USART3，PB10 发送、PB11 接收，115200。8 数据位，无校验，1 停止位。USB 转串口的 TX 接主控板 RX，并共地。云台上的超声波和角度由主控板每 200 ms 发过来。</p>
    <p>页面上的首页、手动、驾驶、自动是按发出的指令估计的。车上已经操作过后，先对齐再重新选择。</p>
  </div>
</template>

<style scoped>
.page { padding: 24px; max-width: 640px; display: flex; flex-direction: column; gap: 12px; }
h2 { font-size: 18px; }
label { display: flex; justify-content: space-between; align-items: center; gap: 12px; }
.check { justify-content: flex-start; }
select, input[type='number'] {
  background: var(--bg-primary);
  border: 1px solid var(--border-color);
  border-radius: 6px;
  padding: 6px 8px;
}
button {
  width: fit-content;
  border: 1px solid var(--color-primary);
  background: var(--bg-tertiary);
  color: var(--color-primary);
  border-radius: 8px;
  padding: 8px 12px;
  cursor: pointer;
}
p { color: var(--text-secondary); font-size: 13px; line-height: 1.6; }
.warn { color: #e04d4d; }
</style>

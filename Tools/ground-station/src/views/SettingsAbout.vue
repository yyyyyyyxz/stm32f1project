<template>
  <div class="page">
    <h2>关于</h2>
    <p>智能网球小车的体验端只连接主控板。云台上的超声波负责看前方距离，打开避障后，60 厘米以内不再向前。</p>
    <p>主控板每 200 毫秒上报一次距离、云台角度和当前状态，界面直接显示这些数据。</p>
  </div>
</template>

<style scoped>
.page { padding: 28px; max-width: 680px; display: flex; flex-direction: column; gap: 12px; }
h2 { font-size: 28px; letter-spacing: -0.03em; }
p { color: var(--text-secondary); line-height: 1.7; }
</style>

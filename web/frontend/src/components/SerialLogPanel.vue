<script setup>
import { ref } from 'vue'

defineProps({
  logs: { type: Array, default: () => [] },
})

const expanded = ref(true)
const levelColor = {
  INFO: '#5dade2',
  PARSE: '#2ecc71',
  EVENT: '#f39c12',
  COMMENTARY: '#e67e22',
  WARN: '#e74c3c',
  ERROR: '#c0392b',
}
</script>

<template>
  <div class="card log-panel">
    <div class="head" @click="expanded = !expanded">
      <span>串口监听日志（中文注释）</span>
      <span>{{ expanded ? '收起 ▲' : '展开 ▼' }}</span>
    </div>
    <div v-show="expanded" class="log-body">
      <div v-if="!logs.length" class="empty">等待串口数据…</div>
      <div v-for="(log, i) in logs" :key="i" class="log-line">
        <span class="ts">{{ log.ts?.slice(11, 19) || '' }}</span>
        <span class="level" :style="{ color: levelColor[log.level] || '#aaa' }">[{{ log.level }}]</span>
        <span>{{ log.message }}</span>
      </div>
    </div>
  </div>
</template>

<style scoped>
.head {
  display: flex;
  justify-content: space-between;
  cursor: pointer;
  font-weight: 600;
  margin-bottom: 8px;
}
.log-body {
  max-height: 220px;
  overflow-y: auto;
  font-family: Consolas, 'Courier New', monospace;
  font-size: 12px;
  line-height: 1.7;
}
.log-line { padding: 2px 0; border-bottom: 1px solid #1f2a3d; }
.ts { color: #7f8c8d; margin-right: 8px; }
.level { margin-right: 8px; font-weight: 600; }
.empty { color: #7f8c8d; padding: 12px 0; }
</style>

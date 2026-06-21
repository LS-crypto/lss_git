<script setup>
defineProps({
  items: { type: Array, default: () => [] },
})
</script>

<template>
  <div class="commentary-panel card">
    <div class="panel-head">
      <span>AI 实时讲解 · 通义千问</span>
      <span class="sub">比分变化即时播报</span>
    </div>
    <div v-if="!items.length" class="empty">等待比赛事件…</div>
    <div v-for="(item, idx) in [...items].reverse()" :key="item.commentary_id || idx" class="item" :class="{ latest: idx === 0 }">
      <div class="meta">
        <el-tag size="small" type="warning">{{ item.event_label || item.event_type || '动态' }}</el-tag>
        <span v-if="item.status === 'pending'" class="pending">AI 正在润色…</span>
      </div>
      <div class="content">{{ item.content }}</div>
    </div>
  </div>
</template>

<style scoped>
.panel-head {
  display: flex;
  justify-content: space-between;
  margin-bottom: 12px;
  font-weight: 600;
}
.sub { color: #95a5a6; font-size: 12px; font-weight: normal; }
.empty { color: #7f8c8d; padding: 20px 0; text-align: center; }
.item {
  border-left: 3px solid #34495e;
  padding: 10px 12px;
  margin-bottom: 10px;
  background: #101827;
  border-radius: 8px;
}
.item.latest {
  border-left-color: #f39c12;
  box-shadow: 0 0 12px rgba(243, 156, 18, 0.2);
}
.meta { display: flex; gap: 10px; align-items: center; margin-bottom: 6px; }
.pending { color: #f39c12; font-size: 12px; }
.content { line-height: 1.6; font-size: 15px; }
</style>

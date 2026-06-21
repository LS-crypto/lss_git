<script setup>
import { computed, onMounted, onUnmounted } from 'vue'
import { useLiveStore } from '../stores/live'
import { getLive } from '../api'
import ScoreBarChart from '../components/charts/ScoreBarChart.vue'
import FoulBarChart from '../components/charts/FoulBarChart.vue'
import TimeGaugeChart from '../components/charts/TimeGaugeChart.vue'
import ShotClockChart from '../components/charts/ShotClockChart.vue'
import CommentaryPanel from '../components/CommentaryPanel.vue'
import SerialLogPanel from '../components/SerialLogPanel.vue'

const store = useLiveStore()

const stateLabel = computed(() => ({ 0: 'STOP', 1: 'RUN', 2: 'PAUSE' }[store.state.state] || 'ERR'))
const stateClass = computed(() => ({ 0: 'badge-stop', 1: 'badge-run', 2: 'badge-pause' }[store.state.state] || ''))
const timeText = computed(() => {
  const m = Math.floor(store.state.time / 60)
  const s = store.state.time % 60
  return `${String(m).padStart(2, '0')}:${String(s).padStart(2, '0')}`
})

onMounted(async () => {
  try {
    const { data } = await getLive()
    store.applyState(data.live)
    store.commentaries = (data.recent_commentaries || []).map((c) => ({
      commentary_id: c.id,
      match_id: c.match_id,
      event_id: c.event_id,
      event_type: c.event_type,
      event_label: c.event_type,
      status: c.status,
      content: c.content,
    }))
  } catch (_) { /* backend offline */ }
  store.connectWs()
})

onUnmounted(() => store.disconnectWs())
</script>

<template>
  <div class="page live-page">
    <div class="top-bar">
      <h1>篮球计分器 · 实时大屏</h1>
      <div class="status-row">
        <el-tag :type="store.state.connected ? 'success' : 'danger'">
          USB {{ store.state.connected ? '已连接' : '未连接' }}
        </el-tag>
        <span :class="stateClass">状态: {{ stateLabel }}</span>
      </div>
      <p class="readonly-tip">本系统仅展示信息，所有计分操作请使用硬件按键完成</p>
    </div>

    <div class="grid">
      <div class="score-board card">
        <div class="teams">
          <div class="team home">
            <div class="name">HOME</div>
            <div class="score">{{ store.state.a_score }}</div>
            <div class="foul">犯规 {{ store.state.a_foul }}</div>
          </div>
          <div class="vs">VS</div>
          <div class="team away">
            <div class="name">AWAY</div>
            <div class="score">{{ store.state.b_score }}</div>
            <div class="foul">犯规 {{ store.state.b_foul }}</div>
          </div>
        </div>
        <div class="timers">
          <div>比赛时间 <strong>{{ timeText }}</strong></div>
          <div>24秒进攻 <strong>{{ store.state.attack }}s</strong></div>
        </div>
      </div>

      <div class="charts card">
        <h3>比分对比</h3>
        <ScoreBarChart :a-score="store.state.a_score" :b-score="store.state.b_score" />
        <h3>犯规统计</h3>
        <FoulBarChart :a-foul="store.state.a_foul" :b-foul="store.state.b_foul" />
      </div>

      <div class="charts card">
        <h3>比赛倒计时</h3>
        <TimeGaugeChart :time="store.state.time" />
        <h3>进攻计时</h3>
        <ShotClockChart :attack="store.state.attack" />
      </div>

      <div class="side-panels">
        <CommentaryPanel :items="store.commentaries" />
        <SerialLogPanel :logs="store.logs" />
      </div>
    </div>
  </div>
</template>

<style scoped>
.live-page h1 { font-size: 24px; margin-bottom: 8px; }
.status-row { display: flex; gap: 16px; align-items: center; }
.grid {
  display: grid;
  grid-template-columns: 1.2fr 1fr 1fr;
  gap: 16px;
  margin-top: 16px;
}
.side-panels { grid-column: 1 / -1; display: grid; grid-template-columns: 1fr 1fr; gap: 16px; }
.score-board { text-align: center; }
.teams { display: flex; justify-content: center; align-items: center; gap: 30px; margin: 20px 0; }
.team .name { color: #95a5a6; margin-bottom: 8px; }
.team .score { font-size: 64px; font-weight: 700; }
.home .score { color: #e67e22; }
.away .score { color: #3498db; }
.vs { font-size: 24px; color: #7f8c8d; }
.timers { display: flex; justify-content: center; gap: 40px; color: #bdc3c7; margin-top: 16px; }
.charts h3 { margin-bottom: 8px; color: #bdc3c7; font-size: 14px; }
@media (max-width: 1100px) {
  .grid { grid-template-columns: 1fr; }
  .side-panels { grid-template-columns: 1fr; }
}
</style>

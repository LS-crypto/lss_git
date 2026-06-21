<script setup>
import { onMounted, ref } from 'vue'
import { useRoute } from 'vue-router'
import { getMatch, getMatchEvents, getMatchCommentaries } from '../api'
import ScoreLineChart from '../components/charts/ScoreLineChart.vue'
import FoulBarChart from '../components/charts/FoulBarChart.vue'

const route = useRoute()
const match = ref(null)
const events = ref([])
const commentaries = ref([])

const eventLabels = {
  match_start: '比赛开始', match_pause: '暂停', match_resume: '继续',
  match_end: '结束', score_a: 'HOME得分', score_b: 'AWAY得分',
  foul_a: 'HOME犯规', foul_b: 'AWAY犯规', time_warning: '时间提醒',
}

onMounted(async () => {
  const id = route.params.id
  const [m, e, c] = await Promise.all([
    getMatch(id),
    getMatchEvents(id),
    getMatchCommentaries(id),
  ])
  match.value = m.data
  events.value = e.data
  commentaries.value = c.data
})
</script>

<template>
  <div class="page" v-if="match">
    <router-link to="/matches">← 返回列表</router-link>
    <h1>{{ match.team_a_name }} vs {{ match.team_b_name }}</h1>
    <p>最终比分 {{ match.final_a_score }} - {{ match.final_b_score }} · 犯规 {{ match.final_a_foul }} : {{ match.final_b_foul }}</p>

    <div class="card" style="margin-top:16px">
      <h3>比分走势</h3>
      <ScoreLineChart :events="events" />
    </div>

    <div class="card" style="margin-top:16px">
      <h3>终场犯规</h3>
      <FoulBarChart :a-foul="match.final_a_foul" :b-foul="match.final_b_foul" />
    </div>

    <div class="two-col">
      <div class="card">
        <h3>事件时间线</h3>
        <el-timeline>
          <el-timeline-item v-for="ev in events" :key="ev.id" :timestamp="ev.created_at">
            {{ eventLabels[ev.event_type] || ev.event_type }}
            — 比分 {{ ev.a_score }}:{{ ev.b_score }}
          </el-timeline-item>
        </el-timeline>
      </div>
      <div class="card">
        <h3>AI 讲解回放</h3>
        <div v-for="c in commentaries" :key="c.id" class="comment">
          <el-tag size="small">{{ c.event_type }}</el-tag>
          <p>{{ c.content }}</p>
        </div>
        <div v-if="!commentaries.length" class="empty">暂无讲解记录</div>
      </div>
    </div>
  </div>
</template>

<style scoped>
h1 { margin: 12px 0 8px; }
h3 { margin-bottom: 12px; color: #bdc3c7; }
.two-col { display: grid; grid-template-columns: 1fr 1fr; gap: 16px; margin-top: 16px; }
.comment { margin-bottom: 12px; padding-bottom: 12px; border-bottom: 1px solid #243047; }
.comment p { margin-top: 8px; line-height: 1.6; }
.empty { color: #7f8c8d; }
@media (max-width: 900px) { .two-col { grid-template-columns: 1fr; } }
</style>

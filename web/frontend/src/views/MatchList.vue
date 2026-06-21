<script setup>
import { onMounted, ref } from 'vue'
import { useRouter } from 'vue-router'
import { getMatches } from '../api'

const router = useRouter()
const loading = ref(false)
const items = ref([])
const total = ref(0)
const page = ref(1)

const statusMap = { active: '进行中', completed: '已结束', aborted: '已中断' }

async function load() {
  loading.value = true
  try {
    const { data } = await getMatches(page.value)
    items.value = data.items
    total.value = data.total
  } finally {
    loading.value = false
  }
}

onMounted(load)
</script>

<template>
  <div class="page">
    <h1>历史比赛</h1>
    <p class="readonly-tip">只读查看，不可修改或操控硬件</p>
    <el-table v-loading="loading" :data="items" class="table" @row-click="(row) => router.push(`/matches/${row.id}`)">
      <el-table-column prop="id" label="ID" width="80" />
      <el-table-column label="对阵" min-width="140">
        <template #default="{ row }">{{ row.team_a_name }} vs {{ row.team_b_name }}</template>
      </el-table-column>
      <el-table-column label="比分" width="120">
        <template #default="{ row }">{{ row.final_a_score }} - {{ row.final_b_score }}</template>
      </el-table-column>
      <el-table-column label="犯规" width="100">
        <template #default="{ row }">{{ row.final_a_foul }} : {{ row.final_b_foul }}</template>
      </el-table-column>
      <el-table-column label="状态" width="100">
        <template #default="{ row }">{{ statusMap[row.status] || row.status }}</template>
      </el-table-column>
      <el-table-column prop="started_at" label="开始时间" min-width="180" />
    </el-table>
    <el-pagination
      v-if="total > 20"
      layout="prev, pager, next"
      :total="total"
      :page-size="20"
      v-model:current-page="page"
      @current-change="load"
      style="margin-top: 16px"
    />
  </div>
</template>

<style scoped>
h1 { margin-bottom: 8px; }
.table { margin-top: 16px; cursor: pointer; }
:deep(.el-table) { background: #141e30; --el-table-tr-bg-color: #141e30; --el-table-header-bg-color: #101827; }
:deep(.el-table th), :deep(.el-table td) { color: #e8edf5; }
</style>

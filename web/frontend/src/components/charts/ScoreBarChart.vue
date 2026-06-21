<script setup>
import { computed } from 'vue'
import VChart from 'vue-echarts'
import { use } from 'echarts/core'
import { BarChart } from 'echarts/charts'
import { GridComponent, TooltipComponent } from 'echarts/components'
import { CanvasRenderer } from 'echarts/renderers'

use([BarChart, GridComponent, TooltipComponent, CanvasRenderer])

const props = defineProps({
  aScore: { type: Number, default: 0 },
  bScore: { type: Number, default: 0 },
})

const option = computed(() => ({
  backgroundColor: 'transparent',
  tooltip: { trigger: 'axis' },
  grid: { left: 80, right: 30, top: 20, bottom: 20 },
  xAxis: { type: 'value', axisLabel: { color: '#aaa' }, splitLine: { lineStyle: { color: '#243047' } } },
  yAxis: {
    type: 'category',
    data: ['HOME', 'AWAY'],
    axisLabel: { color: '#ddd', fontSize: 14 },
  },
  series: [{
    type: 'bar',
    data: [
      { value: props.aScore, itemStyle: { color: '#e67e22' } },
      { value: props.bScore, itemStyle: { color: '#3498db' } },
    ],
    label: { show: true, position: 'right', color: '#fff', fontSize: 16 },
    animationDuration: 500,
  }],
}))
</script>

<template>
  <VChart :option="option" autoresize style="height: 180px; width: 100%" />
</template>

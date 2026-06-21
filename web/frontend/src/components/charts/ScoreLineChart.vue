<script setup>
import { computed } from 'vue'
import VChart from 'vue-echarts'
import { use } from 'echarts/core'
import { LineChart } from 'echarts/charts'
import { GridComponent, LegendComponent, TooltipComponent } from 'echarts/components'
import { CanvasRenderer } from 'echarts/renderers'

use([LineChart, GridComponent, LegendComponent, TooltipComponent, CanvasRenderer])

const props = defineProps({
  events: { type: Array, default: () => [] },
})

const option = computed(() => {
  const labels = props.events.map((_, i) => `#${i + 1}`)
  return {
    backgroundColor: 'transparent',
    tooltip: { trigger: 'axis' },
    legend: { data: ['HOME', 'AWAY'], textStyle: { color: '#ccc' } },
    grid: { left: 50, right: 20, top: 40, bottom: 30 },
    xAxis: { type: 'category', data: labels, axisLabel: { color: '#aaa' } },
    yAxis: { type: 'value', axisLabel: { color: '#aaa' }, splitLine: { lineStyle: { color: '#243047' } } },
    series: [
      {
        name: 'HOME',
        type: 'line',
        smooth: true,
        data: props.events.map((e) => e.a_score),
        itemStyle: { color: '#e67e22' },
      },
      {
        name: 'AWAY',
        type: 'line',
        smooth: true,
        data: props.events.map((e) => e.b_score),
        itemStyle: { color: '#3498db' },
      },
    ],
  }
})
</script>

<template>
  <VChart :option="option" autoresize style="height: 280px; width: 100%" />
</template>

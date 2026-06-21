<script setup>
import { computed } from 'vue'
import VChart from 'vue-echarts'
import { use } from 'echarts/core'
import { BarChart } from 'echarts/charts'
import { GridComponent, TooltipComponent } from 'echarts/components'
import { CanvasRenderer } from 'echarts/renderers'

use([BarChart, GridComponent, TooltipComponent, CanvasRenderer])

const props = defineProps({
  aFoul: { type: Number, default: 0 },
  bFoul: { type: Number, default: 0 },
})

const option = computed(() => ({
  backgroundColor: 'transparent',
  tooltip: { trigger: 'axis' },
  grid: { left: 50, right: 20, top: 20, bottom: 30 },
  xAxis: {
    type: 'category',
    data: ['HOME', 'AWAY'],
    axisLabel: { color: '#ddd' },
  },
  yAxis: {
    type: 'value',
    max: 5,
    axisLabel: { color: '#aaa' },
    splitLine: { lineStyle: { color: '#243047' } },
  },
  series: [{
    type: 'bar',
    data: [
      { value: props.aFoul, itemStyle: { color: '#e67e22' } },
      { value: props.bFoul, itemStyle: { color: '#3498db' } },
    ],
    label: { show: true, position: 'top', color: '#fff' },
  }],
}))
</script>

<template>
  <VChart :option="option" autoresize style="height: 180px; width: 100%" />
</template>

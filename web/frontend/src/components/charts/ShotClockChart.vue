<script setup>
import { computed } from 'vue'
import VChart from 'vue-echarts'
import { use } from 'echarts/core'
import { GaugeChart } from 'echarts/charts'
import { CanvasRenderer } from 'echarts/renderers'

use([GaugeChart, CanvasRenderer])

const props = defineProps({
  attack: { type: Number, default: 24 },
})

const option = computed(() => {
  const danger = props.attack <= 5
  return {
    backgroundColor: 'transparent',
    series: [{
      type: 'gauge',
      min: 0,
      max: 24,
      splitNumber: 6,
      axisLine: { lineStyle: { width: 10, color: [[1, '#243047']] } },
      axisTick: { show: false },
      splitLine: { length: 8, lineStyle: { color: '#666' } },
      axisLabel: { color: '#aaa', distance: 12 },
      pointer: { width: 4 },
      detail: {
        formatter: '{value}s',
        color: danger ? '#e74c3c' : '#f1c40f',
        fontSize: 22,
      },
      data: [{ value: props.attack }],
      itemStyle: { color: danger ? '#e74c3c' : '#f1c40f' },
    }],
  }
})
</script>

<template>
  <VChart :option="option" autoresize style="height: 200px; width: 100%" />
</template>

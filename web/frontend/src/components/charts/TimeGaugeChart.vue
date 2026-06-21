<script setup>
import { computed } from 'vue'
import VChart from 'vue-echarts'
import { use } from 'echarts/core'
import { GaugeChart } from 'echarts/charts'
import { TooltipComponent } from 'echarts/components'
import { CanvasRenderer } from 'echarts/renderers'

use([GaugeChart, TooltipComponent, CanvasRenderer])

const props = defineProps({
  time: { type: Number, default: 2400 },
  maxTime: { type: Number, default: 2400 },
})

const option = computed(() => {
  const pct = Math.round((props.time / props.maxTime) * 100)
  const m = Math.floor(props.time / 60)
  const s = props.time % 60
  return {
    backgroundColor: 'transparent',
    series: [{
      type: 'gauge',
      startAngle: 200,
      endAngle: -20,
      min: 0,
      max: 100,
      progress: { show: true, width: 14 },
      axisLine: { lineStyle: { width: 14, color: [[1, '#243047']] } },
      axisTick: { show: false },
      splitLine: { show: false },
      axisLabel: { show: false },
      pointer: { show: false },
      detail: {
        valueAnimation: true,
        formatter: `${String(m).padStart(2, '0')}:${String(s).padStart(2, '0')}`,
        color: pct < 15 ? '#e74c3c' : '#2ecc71',
        fontSize: 28,
        offsetCenter: [0, 0],
      },
      data: [{ value: pct }],
      itemStyle: { color: pct < 15 ? '#e74c3c' : '#2ecc71' },
    }],
  }
})
</script>

<template>
  <VChart :option="option" autoresize style="height: 200px; width: 100%" />
</template>

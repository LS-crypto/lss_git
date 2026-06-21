import { defineStore } from 'pinia'
import { ref } from 'vue'

export const useLiveStore = defineStore('live', () => {
  const state = ref({
    a_score: 0,
    b_score: 0,
    a_foul: 0,
    b_foul: 0,
    time: 2400,
    attack: 24,
    state: 0,
    match_id: null,
    connected: false,
  })
  const commentaries = ref([])
  const logs = ref([])
  let ws = null
  let reconnectTimer = null

  function applyState(data) {
    state.value = { ...state.value, ...data }
  }

  function addCommentary(item) {
    const idx = commentaries.value.findIndex((c) => c.commentary_id === item.commentary_id)
    if (idx >= 0) {
      commentaries.value[idx] = { ...commentaries.value[idx], ...item }
    } else {
      commentaries.value.push(item)
      if (commentaries.value.length > 50) commentaries.value.shift()
    }
  }

  function addLog(item) {
    logs.value.push(item)
    if (logs.value.length > 200) logs.value.shift()
  }

  function connectWs() {
    if (ws) return
    const proto = location.protocol === 'https:' ? 'wss' : 'ws'
    ws = new WebSocket(`${proto}://${location.host}/ws/live`)
    ws.onmessage = (ev) => {
      const data = JSON.parse(ev.data)
      if (data.type === 'state') applyState(data)
      else if (data.type === 'commentary') addCommentary(data)
      else if (data.type === 'log') addLog(data)
    }
    ws.onclose = () => {
      ws = null
      reconnectTimer = setTimeout(connectWs, 3000)
    }
    ws.onerror = () => ws?.close()
  }

  function disconnectWs() {
    clearTimeout(reconnectTimer)
    ws?.close()
    ws = null
  }

  return { state, commentaries, logs, applyState, addCommentary, addLog, connectWs, disconnectWs }
})

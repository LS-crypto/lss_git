import axios from 'axios'

const api = axios.create({ baseURL: '/api', timeout: 10000 })

export const getLive = () => api.get('/live')
export const getDeviceStatus = () => api.get('/device/status')
export const getMatches = (page = 1, pageSize = 20) =>
  api.get('/matches', { params: { page, page_size: pageSize } })
export const getMatch = (id) => api.get(`/matches/${id}`)
export const getMatchEvents = (id) => api.get(`/matches/${id}/events`)
export const getMatchCommentaries = (id) => api.get(`/matches/${id}/commentaries`)

export default api

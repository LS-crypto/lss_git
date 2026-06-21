import { createRouter, createWebHistory } from 'vue-router'
import LiveDashboard from '../views/LiveDashboard.vue'
import MatchList from '../views/MatchList.vue'
import MatchDetail from '../views/MatchDetail.vue'

export default createRouter({
  history: createWebHistory(),
  routes: [
    { path: '/', name: 'live', component: LiveDashboard },
    { path: '/matches', name: 'matches', component: MatchList },
    { path: '/matches/:id', name: 'match-detail', component: MatchDetail },
  ],
})

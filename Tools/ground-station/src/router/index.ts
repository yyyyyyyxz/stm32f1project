import { createRouter, createWebHashHistory } from 'vue-router'

const router = createRouter({
  history: createWebHashHistory(),
  routes: [
    { path: '/', name: 'dashboard', component: () => import('../views/Dashboard.vue') },
    { path: '/messages', name: 'messages', component: () => import('../views/Messages.vue') },
    {
      path: '/settings',
      component: () => import('../views/Settings.vue'),
      redirect: '/settings/comm',
      children: [
        { path: 'comm', name: 'settings-comm', component: () => import('../views/SettingsComm.vue') },
        { path: 'about', name: 'settings-about', component: () => import('../views/SettingsAbout.vue') },
      ],
    },
  ],
})

export default router

import { createRouter, createWebHashHistory } from 'vue-router'
import { auth } from './auth'
import AdminLayout from './layout/AdminLayout.vue'
import LoginView from './modules/account/LoginView.vue'
import RegisterView from './modules/account/RegisterView.vue'
import UsersView from './modules/account/UsersView.vue'
import ChangePasswordView from './modules/account/ChangePasswordView.vue'
import HomeView from './modules/platform/HomeView.vue'

const router = createRouter({
  history: createWebHashHistory(),
  routes: [
    {
      path: '/login',
      name: 'login',
      component: LoginView,
      meta: { guest: true, title: '登录' },
    },
    {
      path: '/register',
      name: 'register',
      component: RegisterView,
      meta: { guest: true, title: '注册' },
    },
    {
      path: '/',
      component: AdminLayout,
      meta: { requiresAuth: true },
      children: [
        { path: '', name: 'home', component: HomeView, meta: { title: '首页' } },
        {
          path: 'users',
          name: 'users',
          component: UsersView,
          meta: { title: '用户管理', requiresAdmin: true },
        },
        {
          path: 'change-password',
          name: 'changePassword',
          component: ChangePasswordView,
          meta: { title: '修改密码' },
        },
      ],
    },
    { path: '/:pathMatch(.*)*', redirect: '/' },
  ],
})

router.beforeEach((to) => {
  const requiresAuth = to.matched.some((record) => record.meta.requiresAuth)
  const guestOnly = to.matched.some((record) => record.meta.guest)
  const requiresAdmin = to.matched.some((record) => record.meta.requiresAdmin)

  if (requiresAuth && !auth.token) {
    return { name: 'login' }
  }
  if (guestOnly && auth.token) {
    return { name: 'home' }
  }
  if (requiresAdmin && auth.user && auth.user.role !== 'admin') {
    return { name: 'home' }
  }
  return true
})

export default router

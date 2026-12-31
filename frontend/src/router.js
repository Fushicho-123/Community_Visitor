import { createRouter, createWebHashHistory } from 'vue-router'
import { auth } from './auth'
import AdminLayout from './layout/AdminLayout.vue'
import LoginView from './modules/account/LoginView.vue'
import RegisterView from './modules/account/RegisterView.vue'
import UsersView from './modules/account/UsersView.vue'
import ChangePasswordView from './modules/account/ChangePasswordView.vue'
import ResidentsView from './modules/resident/ResidentsView.vue'
import CheckInView from './modules/visit/CheckInView.vue'
import ActiveVisitsView from './modules/visit/ActiveVisitsView.vue'
import HistoryView from './modules/visit/HistoryView.vue'
import VisitorRequestsView from './modules/visit/VisitorRequestsView.vue'
import PublicVisitorView from './modules/visitor/PublicVisitorView.vue'
import AbnormalEventsView from './modules/security/AbnormalEventsView.vue'
import ReportsView from './modules/security/ReportsView.vue'
import HomeView from './modules/platform/HomeView.vue'
import ExportView from './modules/platform/ExportView.vue'
import VisitorQrView from './modules/platform/VisitorQrView.vue'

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
      path: '/visitor',
      name: 'publicVisitor',
      component: PublicVisitorView,
      meta: { title: '访客登记' },
    },
    {
      path: '/',
      component: AdminLayout,
      meta: { requiresAuth: true },
      children: [
        { path: '', name: 'home', component: HomeView, meta: { title: '首页' } },
        {
          path: 'checkin',
          name: 'checkin',
          component: CheckInView,
          meta: { title: '访客签入' },
        },
        {
          path: 'active-visits',
          name: 'activeVisits',
          component: ActiveVisitsView,
          meta: { title: '当前在访' },
        },
        {
          path: 'history',
          name: 'history',
          component: HistoryView,
          meta: { title: '历史记录' },
        },
        {
          path: 'visitor-requests',
          name: 'visitorRequests',
          component: VisitorRequestsView,
          meta: { title: '访客申请审核' },
        },
        {
          path: 'visitor-qr',
          name: 'visitorQr',
          component: VisitorQrView,
          meta: { title: '访客二维码' },
        },
        {
          path: 'abnormal-events',
          name: 'abnormalEvents',
          component: AbnormalEventsView,
          meta: { title: '异常事件登记' },
        },
        {
          path: 'residents',
          name: 'residents',
          component: ResidentsView,
          meta: { title: '居民管理', requiresAdmin: true },
        },
        {
          path: 'users',
          name: 'users',
          component: UsersView,
          meta: { title: '用户管理', requiresAdmin: true },
        },
        {
          path: 'reports',
          name: 'reports',
          component: ReportsView,
          meta: { title: '统计报表', requiresAdmin: true },
        },
        {
          path: 'export',
          name: 'export',
          component: ExportView,
          meta: { title: '导出记录', requiresAdmin: true },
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

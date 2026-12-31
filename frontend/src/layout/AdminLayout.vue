<template>
  <el-container class="shell">
    <el-aside width="236px" class="aside">
      <div class="aside-brand">
        <span class="aside-logo">社</span>
        <div>
          <div class="aside-name">社区访客</div>
          <div class="aside-subtitle">登记管理系统</div>
        </div>
      </div>

      <el-menu
        :default-active="route.path"
        router
        class="menu"
        background-color="#15324f"
        text-color="#b9d2e8"
        active-text-color="#ffffff"
      >
        <el-menu-item-group
          v-for="group in menuGroups"
          :key="group.title"
          :title="group.title"
        >
          <el-menu-item
            v-for="item in group.items"
            :key="item.index"
            :index="item.index"
          >
            <span class="menu-dot"></span>
            <span>{{ item.label }}</span>
          </el-menu-item>
        </el-menu-item-group>
      </el-menu>

      <div class="aside-footer">C++ · SQLite · Vue 3</div>
    </el-aside>

    <el-container class="shell-right">
      <el-header class="header">
        <div class="header-title">{{ route.meta.title || '首页' }}</div>
        <div class="header-right">
          <span class="username">{{ auth.user ? auth.user.username : '未登录' }}</span>
          <el-tag size="small" effect="plain">{{ roleLabel(auth.user && auth.user.role) }}</el-tag>
          <el-button text @click="openKiosk">二维码投屏</el-button>
          <el-button text @click="handleSwitchAccount">切换账户</el-button>
          <el-button text @click="handleLogout">退出登录</el-button>
        </div>
      </el-header>

      <el-main class="main">
        <router-view />
      </el-main>
    </el-container>
  </el-container>
</template>

<script setup>
import { computed } from 'vue'
import { useRoute, useRouter } from 'vue-router'
import { ElMessage } from 'element-plus'
import { auth, roleLabel } from '../auth'
import { logout } from '../api'

const router = useRouter()
const route = useRoute()

const isAdmin = computed(() => auth.user && auth.user.role === 'admin')

function openKiosk() {
  window.open('/kiosk.html', '_blank', 'noopener')
}

const menuGroups = computed(() => {
  const business = [
    { index: '/', label: '首页' },
    { index: '/visitor-requests', label: '访客申请审核' },
    { index: '/abnormal-events', label: '异常事件登记' },
    { index: '/active-visits', label: '当前在访' },
    { index: '/history', label: '历史记录' },
    { index: '/visitor-qr', label: '访客二维码' },
    { index: '/checkin', label: '访客签入' },
  ]

  const groups = [{ title: '业务办理', items: business }]

  if (isAdmin.value) {
    groups.push({
      title: '系统管理',
      items: [
        { index: '/residents', label: '居民管理' },
        { index: '/users', label: '用户管理' },
        { index: '/reports', label: '统计报表' },
        { index: '/export', label: '导出记录' },
      ],
    })
  }

  groups.push({
    title: '个人中心',
    items: [{ index: '/change-password', label: '修改密码' }],
  })

  return groups
})

async function clearSessionAndGoLogin(message) {
  try {
    await logout()
  } catch {
    // 即使后端暂时不可用，也清除本地登录状态。
  }
  auth.clearSession()
  ElMessage.success(message)
  router.replace({ name: 'login' })
}

async function handleLogout() {
  await clearSessionAndGoLogin('已退出登录')
}

async function handleSwitchAccount() {
  await clearSessionAndGoLogin('请登录其他账号')
}
</script>

<style scoped>
.shell {
  height: 100vh;
  min-height: 100vh;
}

.aside {
  display: flex;
  flex-direction: column;
  height: 100vh;
  overflow-y: auto;
  background: #15324f;
  color: #fff;
}

.aside-brand {
  display: flex;
  align-items: center;
  gap: 12px;
  padding: 24px 20px 18px;
}

.aside-logo {
  display: inline-flex;
  align-items: center;
  justify-content: center;
  width: 38px;
  height: 38px;
  border-radius: 50%;
  background: #fff;
  color: #15324f;
  font-size: 17px;
  font-weight: 700;
}

.aside-name {
  font-size: 16px;
  font-weight: 600;
  letter-spacing: 1px;
}

.aside-subtitle {
  margin-top: 4px;
  color: #9fc1df;
  font-size: 11px;
  letter-spacing: 1px;
}

.menu {
  flex: 1;
  border-right: none;
}

.menu :deep(.el-menu-item-group__title) {
  padding: 14px 20px 6px;
  color: #6f98bb;
  font-size: 11px;
  letter-spacing: 1px;
}

.menu :deep(.el-menu-item) {
  height: 44px;
  line-height: 44px;
  margin: 4px 12px;
  padding-left: 20px !important;
  border-radius: 6px;
}

.menu :deep(.el-menu-item.is-active) {
  background: rgba(255, 255, 255, 0.13);
}

.menu-dot {
  display: inline-block;
  width: 6px;
  height: 6px;
  margin-right: 10px;
  border-radius: 50%;
  background: currentColor;
  opacity: 0.8;
  vertical-align: middle;
}

.aside-footer {
  padding: 20px;
  color: #7ea3c3;
  font-size: 11px;
  text-align: center;
}

.shell-right {
  min-width: 0;
  height: 100vh;
}

.header {
  display: flex;
  align-items: center;
  justify-content: space-between;
  height: 60px;
  padding: 0 24px;
  border-bottom: 1px solid #e1e8f0;
  background: #fff;
}

.header-title {
  color: #22364a;
  font-size: 16px;
  font-weight: 600;
}

.header-right {
  display: flex;
  align-items: center;
  gap: 12px;
  color: #5b6b7b;
  font-size: 13px;
}

.username {
  color: #35495e;
  font-weight: 600;
}

.main {
  height: calc(100vh - 60px);
  padding: 24px;
  overflow-y: auto;
  background: #f4f7fa;
}
</style>

<template>
  <el-container class="shell">
    <el-aside width="220px" class="aside">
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
        <el-menu-item index="/">
          <span class="menu-dot"></span>
          <span>首页</span>
        </el-menu-item>
      </el-menu>

      <div class="aside-footer">C++ · SQLite · Vue 3</div>
    </el-aside>

    <el-container>
      <el-header class="header">
        <div class="header-title">首页</div>
        <div class="header-right">
          <span class="username">{{ auth.user ? auth.user.username : '未登录' }}</span>
          <el-tag size="small" effect="plain">{{ roleLabel(auth.user && auth.user.role) }}</el-tag>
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
import { useRoute, useRouter } from 'vue-router'
import { ElMessage } from 'element-plus'
import { auth, roleLabel } from '../auth'
import { logout } from '../api'

const router = useRouter()
const route = useRoute()

async function handleLogout() {
  try {
    await logout()
  } catch {
    // 即使后端暂时不可用，也清除本地登录状态。
  }
  auth.clearSession()
  ElMessage.success('已退出登录')
  router.replace({ name: 'login' })
}
</script>

<style scoped>
.shell {
  min-height: 100vh;
}

.aside {
  display: flex;
  flex-direction: column;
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
  border-right: none;
}

.menu :deep(.el-menu-item) {
  height: 48px;
  line-height: 48px;
  margin: 4px 12px;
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
  margin-top: auto;
  padding: 20px;
  color: #7ea3c3;
  font-size: 11px;
  text-align: center;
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
  min-height: calc(100vh - 60px);
  padding: 24px;
  background: #f4f7fa;
}
</style>

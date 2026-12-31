<template>
  <div class="page">
    <section class="welcome-card">
      <div>
        <div class="welcome-kicker">COMMUNITY VISITOR</div>
        <h2 class="welcome-title">你好，{{ auth.user ? auth.user.username : '' }}</h2>
        <p class="welcome-text">
          当前身份为{{ roleLabel(auth.user && auth.user.role) }}。{{
            isAdmin
              ? '可以管理居民档案、办理访客签入/签离，查看当前在访和历史记录。'
              : '可以办理访客签入/签离，查看当前在访和本人登记的历史记录。'
          }}
        </p>
      </div>
      <el-button :loading="loading" @click="loadOverview">刷新概览</el-button>
    </section>

    <section class="stat-grid">
      <div class="stat-card">
        <div class="stat-label">当前在访</div>
        <div class="stat-value">{{ activeCount }}</div>
        <div class="stat-note">尚未签离的访客</div>
      </div>
      <div class="stat-card">
        <div class="stat-label">居民档案</div>
        <div class="stat-value">{{ residentCount }}</div>
        <div class="stat-note">可用于选择被访居民</div>
      </div>
    </section>

    <section class="panel quick-panel">
      <div class="panel-header">
        <h3 class="panel-title">快捷操作</h3>
        <span class="panel-subtitle">常用入口</span>
      </div>
      <div class="quick-links">
        <el-button type="primary" @click="router.push({ name: 'checkin' })">访客签入</el-button>
        <el-button @click="router.push({ name: 'activeVisits' })">当前在访</el-button>
        <el-button @click="router.push({ name: 'history' })">历史记录</el-button>
        <el-button v-if="isAdmin" @click="router.push({ name: 'residents' })">居民管理</el-button>
        <el-button v-if="isAdmin" @click="router.push({ name: 'users' })">用户管理</el-button>
      </div>
    </section>
  </div>
</template>

<script setup>
import { computed, onMounted, ref } from 'vue'
import { useRouter } from 'vue-router'
import { ElMessage } from 'element-plus'
import { auth, roleLabel } from '../../auth'
import { activeVisits, listResidents } from '../../api'

const router = useRouter()
const isAdmin = computed(() => auth.user && auth.user.role === 'admin')
const loading = ref(false)
const activeCount = ref(0)
const residentCount = ref(0)

async function loadOverview() {
  loading.value = true
  try {
    const [activePayload, residentPayload] = await Promise.all([
      activeVisits(),
      listResidents(),
    ])
    activeCount.value = activePayload.data.length
    residentCount.value = residentPayload.data.length
  } catch (error) {
    ElMessage.error(error.message || '无法加载概览数据')
  } finally {
    loading.value = false
  }
}

onMounted(loadOverview)
</script>

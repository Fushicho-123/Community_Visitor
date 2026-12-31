<template>
  <div class="page">
    <section class="welcome-card">
      <div>
        <div class="welcome-kicker">COMMUNITY VISITOR</div>
        <h2 class="welcome-title">你好，{{ auth.user ? auth.user.username : '' }}</h2>
        <p class="welcome-text">
          当前身份为{{ roleLabel(auth.user && auth.user.role) }}。{{
            isAdmin ? '可以查看全部访客和来访记录。' : '在访和历史记录只显示本人登记的数据。'
          }}可以在左侧选择业务页面，完成访客登记、在访管理和查询。
        </p>
      </div>
      <el-button :loading="loading" @click="loadOverview">刷新概览</el-button>
    </section>

    <section class="stat-grid">
      <div v-for="card in summaryCards" :key="card.label" class="stat-card">
        <div class="stat-label">{{ card.label }}</div>
        <div class="stat-value">{{ card.value }}</div>
        <div class="stat-note">{{ card.note }}</div>
      </div>
    </section>

    <section class="panel quick-panel">
      <div class="panel-header">
        <h3 class="panel-title">快捷操作</h3>
        <span class="panel-subtitle">常用业务入口</span>
      </div>
      <div class="quick-links">
        <el-button type="primary" @click="openKiosk">
          二维码投屏
        </el-button>
        <el-button @click="router.push({ name: 'visitorRequests' })">
          访客申请审核
        </el-button>
        <el-button @click="router.push({ name: 'visitorQr' })">
          访客二维码
        </el-button>
        <el-button @click="router.push({ name: 'abnormalEvents' })">
          异常事件登记
        </el-button>
        <el-button @click="router.push({ name: 'checkin' })">
          访客签入
        </el-button>
        <el-button @click="router.push({ name: 'activeVisits' })">
          当前在访
        </el-button>
        <el-button @click="router.push({ name: 'history' })">
          历史记录
        </el-button>
        <el-button v-if="isAdmin" @click="router.push({ name: 'reports' })">
          统计报表
        </el-button>
        <el-button v-if="isAdmin" @click="router.push({ name: 'export' })">
          导出记录
        </el-button>
      </div>
    </section>

    <section class="panel">
      <div class="panel-header">
        <h3 class="panel-title">业务提示</h3>
        <span class="panel-subtitle">原控制台版本的核心规则</span>
      </div>
      <ul class="rule-list">
        <li>同一姓名和手机号视为同一访客，会自动复用访客信息并更新单位、车牌等资料。</li>
        <li>同一访客只能存在一条未签离记录。</li>
        <li>异常事件统一在“异常事件登记”中处理，不参与自动签入拦截规则。</li>
        <li>签离只针对当前“在访”的记录。</li>
      </ul>
    </section>
  </div>
</template>

<script setup>
import { computed, onMounted, reactive, ref } from 'vue'
import { useRouter } from 'vue-router'
import { ElMessage } from 'element-plus'
import { auth, roleLabel } from '../../auth'
import { activeVisits, listResidents, statistics } from '../../api'

const router = useRouter()
const isAdmin = computed(() => auth.user && auth.user.role === 'admin')

function openKiosk() {
  window.open('/kiosk.html', '_blank', 'noopener')
}
const loading = ref(false)
const overview = reactive({
  admin: null,
  activeCount: 0,
  residentCount: 0,
})

const summaryCards = computed(() => {
  if (isAdmin.value) {
    const stats = overview.admin || {
      activeVisits: 0,
      todayCheckIns: 0,
      todayCheckOuts: 0,
      totalRecords: 0,
      abnormalEventCount: 0,
    }
    return [
      {
        label: '当前在访',
        value: stats.activeVisits,
        note: '尚未签离的访客记录',
      },
      {
        label: '今日签入',
        value: stats.todayCheckIns,
        note: '今天新增的来访记录',
      },
      {
        label: '今日签离',
        value: stats.todayCheckOuts,
        note: '今天完成的离开登记',
      },
      {
        label: '累计来访',
        value: stats.totalRecords,
        note: `异常事件 ${stats.abnormalEventCount} 件`,
      },
    ]
  }

  return [
    {
      label: '当前在访',
      value: overview.activeCount,
      note: '可以前往“当前在访”办理签离',
    },
    {
      label: '居民档案',
      value: overview.residentCount,
      note: '签入时选择对应的被访居民',
    },
  ]
})

async function loadOverview() {
  loading.value = true
  try {
    if (isAdmin.value) {
      const payload = await statistics()
      overview.admin = payload.data
    } else {
      const [activePayload, residentPayload] = await Promise.all([
        activeVisits(),
        listResidents(),
      ])
      overview.activeCount = activePayload.data.length
      overview.residentCount = residentPayload.data.length
    }
  } catch (error) {
    ElMessage.error(error.message || '无法加载概览数据')
  } finally {
    loading.value = false
  }
}

onMounted(loadOverview)
</script>

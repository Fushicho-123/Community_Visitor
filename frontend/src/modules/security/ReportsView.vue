<template>
  <div class="page">
    <div class="page-head">
      <div>
        <h2 class="page-title">统计报表</h2>
        <p class="page-tip">统计访客数量、在访情况、今日办理量和高频楼栋、来访事由。</p>
      </div>
      <el-button :loading="loading" @click="loadStatistics">刷新</el-button>
    </div>

    <template v-if="data">
      <section class="stat-grid report-grid">
        <div class="stat-card">
          <div class="stat-label">访客总数</div>
          <div class="stat-value">{{ data.totalVisitors }}</div>
          <div class="stat-note">按姓名 + 手机号去重后的访客数</div>
        </div>
        <div class="stat-card">
          <div class="stat-label">来访记录</div>
          <div class="stat-value">{{ data.totalRecords }}</div>
          <div class="stat-note">全部历史来访记录</div>
        </div>
        <div class="stat-card">
          <div class="stat-label">当前在访</div>
          <div class="stat-value">{{ data.activeVisits }}</div>
          <div class="stat-note">尚未签离的来访记录</div>
        </div>
        <div class="stat-card">
          <div class="stat-label">今日签入</div>
          <div class="stat-value">{{ data.todayCheckIns }}</div>
          <div class="stat-note">今天办理的签入</div>
        </div>
        <div class="stat-card">
          <div class="stat-label">今日签离</div>
          <div class="stat-value">{{ data.todayCheckOuts }}</div>
          <div class="stat-note">今天办理的签离</div>
        </div>
        <div class="stat-card">
          <div class="stat-label">异常事件登记数量</div>
          <div class="stat-value">{{ data.abnormalEventCount }}</div>
          <div class="stat-note">已登记的异常事件总数</div>
        </div>
        <div class="stat-card">
          <div class="stat-label">平均停留</div>
          <div class="stat-value">{{ Number(data.averageMinutes || 0).toFixed(1) }}</div>
          <div class="stat-note">已完成来访的平均停留分钟数</div>
        </div>
      </section>

      <div class="report-columns">
        <section class="panel">
          <div class="panel-header">
            <h3 class="panel-title">高频来访楼栋</h3>
            <span class="panel-subtitle">按来访记录数排序，最多显示前 3 项</span>
          </div>
          <div v-if="data.topBuildings.length" class="rank-list">
            <div
              v-for="item in data.topBuildings"
              :key="item.label"
              class="rank-item"
            >
              <div class="rank-row">
                <span class="rank-label">{{ item.label }}</span>
                <span class="rank-count">{{ item.count }} 次</span>
              </div>
              <el-progress
                :percentage="percentage(item.count, data.topBuildings)"
                :show-text="false"
                :stroke-width="10"
              />
            </div>
          </div>
          <el-empty v-else description="暂无楼栋统计" :image-size="80" />
        </section>

        <section class="panel">
          <div class="panel-header">
            <h3 class="panel-title">高频来访事由</h3>
            <span class="panel-subtitle">按来访记录数排序，最多显示前 3 项</span>
          </div>
          <div v-if="data.topPurposes.length" class="rank-list">
            <div
              v-for="item in data.topPurposes"
              :key="item.label"
              class="rank-item"
            >
              <div class="rank-row">
                <span class="rank-label">{{ item.label }}</span>
                <span class="rank-count">{{ item.count }} 次</span>
              </div>
              <el-progress
                :percentage="percentage(item.count, data.topPurposes)"
                :show-text="false"
                :stroke-width="10"
              />
            </div>
          </div>
          <el-empty v-else description="暂无来访事由统计" :image-size="80" />
        </section>
      </div>
    </template>

    <section v-else v-loading="loading" class="panel empty-panel">
      <el-empty description="暂无统计数据" :image-size="90" />
    </section>
  </div>
</template>

<script setup>
import { onMounted, ref } from 'vue'
import { ElMessage } from 'element-plus'
import { statistics } from '../../api'

const data = ref(null)
const loading = ref(false)

function percentage(count, list) {
  const max = list.reduce((current, item) => Math.max(current, item.count), 0)
  if (max <= 0) return 0
  return Math.round((count / max) * 100)
}

async function loadStatistics() {
  loading.value = true
  try {
    const payload = await statistics()
    data.value = payload.data
  } catch (error) {
    ElMessage.error(error.message || '加载统计报表失败')
  } finally {
    loading.value = false
  }
}

onMounted(loadStatistics)
</script>

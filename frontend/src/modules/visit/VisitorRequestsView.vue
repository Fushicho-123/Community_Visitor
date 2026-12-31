<template>
  <div class="page">
    <div class="page-head">
      <div>
        <h2 class="page-title">访客申请审核</h2>
        <p class="page-tip">
          手机提交的访客登记申请会进入待审核队列；管理员和门岗都可以审核，审核通过后自动生成正式签入记录。
        </p>
      </div>
      <el-button :loading="loading" @click="loadRequests">刷新</el-button>
    </div>

    <section class="panel">
      <div class="panel-header">
        <h3 class="panel-title">申请列表</h3>
        <div class="panel-tools">
          <el-select v-model="status" style="width: 130px" @change="loadRequests">
            <el-option label="待审核" value="PENDING" />
            <el-option label="全部" value="ALL" />
            <el-option label="已通过" value="APPROVED" />
            <el-option label="已拒绝" value="REJECTED" />
          </el-select>
        </div>
      </div>

      <el-table v-loading="loading" :data="requests" stripe>
        <el-table-column prop="id" label="编号" width="80" />
        <el-table-column prop="name" label="访客姓名" width="110" />
        <el-table-column prop="phone" label="手机号码" width="140" />
        <el-table-column prop="company" label="单位" min-width="130" />
        <el-table-column prop="licensePlate" label="车牌号" width="120" />
        <el-table-column prop="purpose" label="来访事由" min-width="140" />
        <el-table-column label="被访居民" min-width="190">
          <template #default="{ row }">
            {{ row.residentName }}（{{ row.building }}{{ row.unit }}{{ row.room }}）
          </template>
        </el-table-column>
        <el-table-column prop="submittedAt" label="提交时间" width="180" />
        <el-table-column label="状态" width="110">
          <template #default="{ row }">
            <el-tag :type="statusTagType(row.status)" size="small">
              {{ statusText(row.status) }}
            </el-tag>
          </template>
        </el-table-column>
        <el-table-column label="审核信息" min-width="180">
          <template #default="{ row }">
            <span v-if="row.reviewedByUsername">
              {{ row.reviewedByUsername }} · {{ row.reviewedAt }}
            </span>
            <span v-if="row.rejectReason" class="reject-reason">
              原因：{{ row.rejectReason }}
            </span>
          </template>
        </el-table-column>
        <el-table-column label="操作" width="150" fixed="right">
          <template #default="{ row }">
            <template v-if="row.status === 'PENDING'">
              <el-button
                type="primary"
                link
                :loading="actingId === row.id"
                @click="handleApprove(row)"
              >
                通过并签入
              </el-button>
              <el-button
                type="danger"
                link
                :loading="actingId === row.id"
                @click="handleReject(row)"
              >
                拒绝
              </el-button>
            </template>
          </template>
        </el-table-column>
      </el-table>
    </section>
  </div>
</template>

<script setup>
import { onMounted, onUnmounted, ref } from 'vue'
import { ElMessage, ElMessageBox } from 'element-plus'
import {
  approveVisitorRequest,
  listVisitorRequests,
  rejectVisitorRequest,
} from '../../api'

const requests = ref([])
const status = ref('PENDING')
const loading = ref(false)
const actingId = ref(null)
let refreshTimer = null
let activeLoad = false

function statusText(value) {
  if (value === 'APPROVED') return '已通过'
  if (value === 'REJECTED') return '已拒绝'
  return '待审核'
}

function statusTagType(value) {
  if (value === 'APPROVED') return 'success'
  if (value === 'REJECTED') return 'danger'
  return 'warning'
}

async function loadRequests(silent = false) {
  if (activeLoad) return
  activeLoad = true
  if (!silent) loading.value = true
  try {
    const payload = await listVisitorRequests(status.value)
    requests.value = payload.data
  } catch (error) {
    if (!silent) ElMessage.error(error.message || '加载访客申请失败')
  } finally {
    loading.value = false
    activeLoad = false
  }
}

async function handleApprove(row) {
  try {
    await ElMessageBox.confirm(
      `确认通过“${row.name}”的访客申请并完成签入吗？`,
      '审核通过',
      { type: 'warning', confirmButtonText: '通过并签入', cancelButtonText: '取消' },
    )
  } catch {
    return
  }

  actingId.value = row.id
  try {
    const payload = await approveVisitorRequest(row.id)
    ElMessage.success(`审核通过，已生成签入记录 #${payload.data.recordId}`)
    await loadRequests()
  } catch (error) {
    ElMessage.error(error.message || '审核失败')
    await loadRequests(true)
  } finally {
    actingId.value = null
  }
}

async function handleReject(row) {
  let reason = ''
  try {
    const result = await ElMessageBox.prompt(
      `请输入拒绝“${row.name}”的原因，可留空。`,
      '拒绝申请',
      {
        confirmButtonText: '确认拒绝',
        cancelButtonText: '取消',
        inputPlaceholder: '例如：信息不完整、非本小区访客',
      },
    )
    reason = result.value || ''
  } catch {
    return
  }

  actingId.value = row.id
  try {
    await rejectVisitorRequest(row.id, reason.trim())
    ElMessage.success('已拒绝该访客申请')
    await loadRequests()
  } catch (error) {
    ElMessage.error(error.message || '拒绝失败')
  } finally {
    actingId.value = null
  }
}

onMounted(() => {
  loadRequests()
  refreshTimer = window.setInterval(() => {
    if (status.value === 'PENDING' && !actingId.value) {
      loadRequests(true)
    }
  }, 3000)
})

onUnmounted(() => {
  if (refreshTimer) {
    window.clearInterval(refreshTimer)
    refreshTimer = null
  }
})
</script>

<style scoped>
.reject-reason {
  display: block;
  margin-top: 2px;
  color: #c45656;
  font-size: 12px;
}
</style>

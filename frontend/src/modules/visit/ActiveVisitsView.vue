<template>
  <div class="page">
    <div class="page-head">
      <div>
        <h2 class="page-title">当前在访</h2>
        <p class="page-tip">
          {{ isAdmin ? '这里显示全部尚未签离的访客记录。' : '这里只显示本人登记的尚未签离访客记录。' }}
          签离后记录会转入历史查询。
        </p>
      </div>
      <div class="page-actions">
        <el-tag type="primary" effect="plain">在访 {{ records.length }} 人</el-tag>
        <el-button :loading="loading" @click="loadRecords">刷新</el-button>
      </div>
    </div>

    <section class="panel">
      <el-table v-loading="loading" :data="records" stripe>
        <el-table-column prop="recordId" label="记录编号" width="90" />
        <el-table-column prop="visitorId" label="档案ID" width="80" />
        <el-table-column prop="visitorName" label="访客姓名" width="110" />
        <el-table-column prop="phone" label="手机号码" min-width="140" />
        <el-table-column prop="licensePlate" label="车牌号" width="120" />
        <el-table-column label="被访居民" min-width="180">
          <template #default="{ row }">
            {{ row.residentName }}（{{ row.building }}{{ row.unit }}{{ row.room }}）
          </template>
        </el-table-column>
        <el-table-column prop="purpose" label="来访事由" min-width="150" />
        <el-table-column prop="checkInTime" label="进入时间" min-width="165" />
        <el-table-column prop="checkInUser" label="登记人" width="100" />
        <el-table-column label="操作" width="95" fixed="right">
          <template #default="{ row }">
            <el-button
              type="danger"
              size="small"
              :loading="checkingOutId === row.recordId"
              @click="handleCheckOut(row)"
            >
              签离
            </el-button>
          </template>
        </el-table-column>
      </el-table>
    </section>
  </div>
</template>

<script setup>
import { computed, onMounted, ref } from 'vue'
import { ElMessage, ElMessageBox } from 'element-plus'
import { activeVisits as fetchActiveVisits, checkOut } from '../../api'
import { auth } from '../../auth'

const isAdmin = computed(() => auth.user && auth.user.role === 'admin')
const records = ref([])
const loading = ref(false)
const checkingOutId = ref(null)

async function loadRecords() {
  loading.value = true
  try {
    const payload = await fetchActiveVisits()
    records.value = payload.data
  } catch (error) {
    ElMessage.error(error.message || '加载在访记录失败')
  } finally {
    loading.value = false
  }
}

async function handleCheckOut(row) {
  try {
    await ElMessageBox.confirm(
      `确认给访客“${row.visitorName}”办理签离吗？`,
      '签离确认',
      { type: 'warning', confirmButtonText: '确认签离', cancelButtonText: '取消' },
    )
  } catch {
    return
  }

  checkingOutId.value = row.recordId
  try {
    await checkOut(row.recordId)
    ElMessage.success('签离成功')
    await loadRecords()
  } catch (error) {
    ElMessage.error(error.message || '签离失败')
  } finally {
    checkingOutId.value = null
  }
}

onMounted(loadRecords)
</script>

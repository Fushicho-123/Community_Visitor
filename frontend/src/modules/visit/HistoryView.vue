<template>
  <div class="page">
    <div class="page-head">
      <div>
        <h2 class="page-title">历史记录</h2>
        <p class="page-tip">
          {{ isAdmin ? '可以查看并查询全部历史来访记录。' : '只显示本人登记的历史来访记录。' }}
          可按姓名、电话、车牌、楼栋、房间或来访事由查询。
        </p>
      </div>
      <el-button :loading="loading" @click="loadRecords">刷新</el-button>
    </div>

    <section class="panel">
      <div class="panel-header">
        <h3 class="panel-title">记录查询</h3>
        <div class="panel-tools">
          <el-input
            v-model="keyword"
            class="search-input"
            placeholder="输入姓名、电话、车牌、房号或事由"
            clearable
            @keyup.enter="loadRecords"
          />
          <el-button type="primary" :loading="loading" @click="loadRecords">
            查询
          </el-button>
        </div>
      </div>

      <div class="table-summary">
        共显示 {{ records.length }} 条记录，单次最多返回 50 条。
      </div>
      <el-table v-loading="loading" :data="records" stripe>
        <el-table-column prop="recordId" label="编号" width="80" />
        <el-table-column prop="visitorId" label="档案ID" width="80" />
        <el-table-column prop="visitorName" label="访客姓名" width="110" />
        <el-table-column prop="phone" label="手机号码" min-width="135" />
        <el-table-column prop="licensePlate" label="车牌号" width="120" />
        <el-table-column label="被访居民" min-width="180">
          <template #default="{ row }">
            {{ row.residentName }}（{{ row.building }}{{ row.unit }}{{ row.room }}）
          </template>
        </el-table-column>
        <el-table-column prop="purpose" label="来访事由" min-width="145" />
        <el-table-column prop="checkInTime" label="签入时间" min-width="165" />
        <el-table-column label="签离时间" min-width="165">
          <template #default="{ row }">{{ row.checkOutTime || '—' }}</template>
        </el-table-column>
        <el-table-column label="状态" width="90" fixed="right">
          <template #default="{ row }">
            <el-tag :type="row.status === 'IN' ? 'success' : 'info'" size="small">
              {{ row.statusLabel || row.status }}
            </el-tag>
          </template>
        </el-table-column>
        <el-table-column prop="checkInUser" label="签入登记人" width="110" />
        <el-table-column prop="checkOutUser" label="签离登记人" width="110" />
      </el-table>
    </section>
  </div>
</template>

<script setup>
import { computed, onMounted, ref } from 'vue'
import { ElMessage } from 'element-plus'
import { searchHistory } from '../../api'
import { auth } from '../../auth'

const isAdmin = computed(() => auth.user && auth.user.role === 'admin')
const records = ref([])
const keyword = ref('')
const loading = ref(false)

async function loadRecords() {
  loading.value = true
  try {
    const payload = await searchHistory(keyword.value.trim(), 50)
    records.value = payload.data
  } catch (error) {
    ElMessage.error(error.message || '查询历史记录失败')
  } finally {
    loading.value = false
  }
}

onMounted(loadRecords)
</script>

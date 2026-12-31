<template>
  <div class="page">
    <div class="page-head">
      <div>
        <h2 class="page-title">异常事件登记</h2>
        <p class="page-tip">管理员和门岗都可以登记异常事件，并填写后续处理结果。</p>
      </div>
      <div class="page-actions">
        <el-button :loading="loading" @click="loadEvents">刷新</el-button>
        <el-button type="primary" @click="openCreate">新增异常事件</el-button>
      </div>
    </div>

    <section class="panel">
      <div class="panel-header">
        <h3 class="panel-title">事件列表</h3>
        <span class="panel-subtitle">按事件时间倒序，最多显示最近 200 条</span>
      </div>

      <el-table v-loading="loading" :data="events" stripe>
        <el-table-column prop="id" label="编号" width="70" />
        <el-table-column prop="eventTime" label="事件时间" width="175" />
        <el-table-column prop="location" label="地点" width="130" />
        <el-table-column prop="eventType" label="事件类型" width="140" />
        <el-table-column prop="description" label="事件描述" min-width="230" />
        <el-table-column label="处理结果" min-width="220">
          <template #default="{ row }">
            {{ row.handlingResult || '未填写' }}
          </template>
        </el-table-column>
        <el-table-column prop="handlerUsername" label="登记人" width="110" />
        <el-table-column label="操作" width="90" fixed="right">
          <template #default="{ row }">
            <el-button link type="primary" @click="openEdit(row)">编辑</el-button>
          </template>
        </el-table-column>
      </el-table>
    </section>

    <el-dialog
      v-model="dialogVisible"
      :title="editingId ? '编辑异常事件' : '新增异常事件'"
      width="620px"
      append-to-body
      destroy-on-close
    >
      <el-form ref="formRef" :model="form" :rules="rules" label-width="88px">
        <el-form-item label="事件时间" prop="eventTime">
          <el-date-picker
            v-model="form.eventTime"
            type="datetime"
            value-format="YYYY-MM-DD HH:mm:ss"
            placeholder="请选择事件时间"
            style="width: 100%"
          />
        </el-form-item>
        <el-form-item label="地点">
          <el-input v-model="form.location" maxlength="100" placeholder="可留空" />
        </el-form-item>
        <el-form-item label="事件类型" prop="eventType">
          <el-input v-model="form.eventType" maxlength="50" placeholder="例如：访客纠纷、设备故障、车辆异常" />
        </el-form-item>
        <el-form-item label="事件描述" prop="description">
          <el-input
            v-model="form.description"
            type="textarea"
            :rows="3"
            maxlength="500"
            show-word-limit
            placeholder="请描述事件经过"
          />
        </el-form-item>
        <el-form-item label="处理结果">
          <el-input
            v-model="form.handlingResult"
            type="textarea"
            :rows="3"
            maxlength="500"
            show-word-limit
            placeholder="可先登记事件，后续再补充处理结果"
          />
        </el-form-item>
      </el-form>
      <template #footer>
        <el-button @click="dialogVisible = false">取消</el-button>
        <el-button type="primary" :loading="saving" @click="save">保存</el-button>
      </template>
    </el-dialog>
  </div>
</template>

<script setup>
import { onMounted, reactive, ref } from 'vue'
import { ElMessage } from 'element-plus'
import { addAbnormalEvent, listAbnormalEvents, updateAbnormalEvent } from '../../api'

const events = ref([])
const loading = ref(false)
const saving = ref(false)
const dialogVisible = ref(false)
const editingId = ref(null)
const formRef = ref(null)

const form = reactive({
  eventTime: '',
  location: '',
  eventType: '',
  description: '',
  handlingResult: '',
})

const rules = {
  eventTime: [{ required: true, message: '请选择事件时间', trigger: 'change' }],
  eventType: [{ required: true, message: '请输入事件类型', trigger: 'blur' }],
  description: [{ required: true, message: '请输入事件描述', trigger: 'blur' }],
}

function nowText() {
  const date = new Date()
  const pad = (value) => String(value).padStart(2, '0')
  return `${date.getFullYear()}-${pad(date.getMonth() + 1)}-${pad(date.getDate())} ${pad(date.getHours())}:${pad(date.getMinutes())}:${pad(date.getSeconds())}`
}

async function loadEvents() {
  loading.value = true
  try {
    const payload = await listAbnormalEvents()
    events.value = payload.data
  } catch (error) {
    ElMessage.error(error.message || '加载异常事件失败')
  } finally {
    loading.value = false
  }
}

function resetForm() {
  form.eventTime = nowText()
  form.location = ''
  form.eventType = ''
  form.description = ''
  form.handlingResult = ''
}

function openCreate() {
  editingId.value = null
  resetForm()
  dialogVisible.value = true
}

function openEdit(row) {
  editingId.value = row.id
  form.eventTime = row.eventTime
  form.location = row.location || ''
  form.eventType = row.eventType
  form.description = row.description
  form.handlingResult = row.handlingResult || ''
  dialogVisible.value = true
}

async function save() {
  if (!formRef.value || saving.value) return
  const valid = await formRef.value.validate().catch(() => false)
  if (!valid) return

  saving.value = true
  try {
    const payload = {
      id: editingId.value,
      eventTime: form.eventTime,
      location: form.location.trim(),
      eventType: form.eventType.trim(),
      description: form.description.trim(),
      handlingResult: form.handlingResult.trim(),
    }
    if (editingId.value) {
      await updateAbnormalEvent(payload)
      ElMessage.success('异常事件已更新')
    } else {
      await addAbnormalEvent(payload)
      ElMessage.success('异常事件已登记')
    }
    dialogVisible.value = false
    await loadEvents()
  } catch (error) {
    ElMessage.error(error.message || '保存异常事件失败')
  } finally {
    saving.value = false
  }
}

onMounted(loadEvents)
</script>

<style scoped>
.page-actions {
  display: flex;
  gap: 8px;
  flex-wrap: wrap;
}
</style>

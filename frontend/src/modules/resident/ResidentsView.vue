<template>
  <div class="page">
    <div class="page-head">
      <div>
        <h2 class="page-title">居民管理</h2>
        <p class="page-tip">维护被访居民档案，访客签入时从居民列表中选择被访人。</p>
      </div>
      <el-button type="primary" @click="openDialog">新增居民</el-button>
    </div>

    <section class="panel">
      <div class="panel-header">
        <h3 class="panel-title">居民列表</h3>
        <div class="panel-tools">
          <el-input
            v-model="keyword"
            placeholder="搜索姓名、楼栋或房间"
            clearable
            style="width: 240px"
          />
          <el-button :loading="loading" @click="loadResidents">刷新</el-button>
        </div>
      </div>

      <el-table v-loading="loading" :data="filteredResidents" stripe>
        <el-table-column prop="id" label="编号" width="80" />
        <el-table-column prop="name" label="姓名" width="120" />
        <el-table-column prop="building" label="楼栋" width="110" />
        <el-table-column prop="unit" label="单元" width="100" />
        <el-table-column prop="room" label="房间号" width="110" />
        <el-table-column prop="phone" label="联系电话" min-width="160" />
        <el-table-column label="操作" width="150" fixed="right">
          <template #default="{ row }">
            <el-button type="primary" link @click="openEditDialog(row)">编辑</el-button>
            <el-button
              type="danger"
              link
              :loading="deletingId === row.id"
              @click="handleDelete(row)"
            >
              删除
            </el-button>
          </template>
        </el-table-column>
      </el-table>
    </section>

    <el-dialog v-model="dialogVisible" :title="dialogTitle" width="480px" @closed="resetForm">
      <el-form ref="formRef" :model="form" :rules="rules" label-width="80px">
        <el-form-item label="姓名" prop="name">
          <el-input v-model="form.name" placeholder="请输入居民姓名" maxlength="50" />
        </el-form-item>
        <el-form-item label="楼栋" prop="building">
          <el-input v-model="form.building" placeholder="例如：1号楼" />
        </el-form-item>
        <el-form-item label="单元" prop="unit">
          <el-input v-model="form.unit" placeholder="例如：1单元" />
        </el-form-item>
        <el-form-item label="房间号" prop="room">
          <el-input v-model="form.room" placeholder="例如：101" />
        </el-form-item>
        <el-form-item label="联系电话" prop="phone">
          <el-input v-model="form.phone" placeholder="可留空" />
        </el-form-item>
      </el-form>
      <template #footer>
        <el-button @click="dialogVisible = false">取消</el-button>
        <el-button type="primary" :loading="submitting" @click="submit">保存</el-button>
      </template>
    </el-dialog>
  </div>
</template>

<script setup>
import { computed, onMounted, reactive, ref } from 'vue'
import { ElMessage, ElMessageBox } from 'element-plus'
import { createResident, deleteResident, listResidents, updateResident } from '../../api'

const residents = ref([])
const keyword = ref('')
const loading = ref(false)
const dialogVisible = ref(false)
const submitting = ref(false)
const deletingId = ref(null)
const editingId = ref(null)
const formRef = ref(null)

const form = reactive({
  name: '',
  building: '',
  unit: '',
  room: '',
  phone: '',
})

const rules = {
  name: [{ required: true, message: '请输入居民姓名', trigger: 'blur' }],
  building: [{ required: true, message: '请输入楼栋', trigger: 'blur' }],
  unit: [{ required: true, message: '请输入单元', trigger: 'blur' }],
  room: [{ required: true, message: '请输入房间号', trigger: 'blur' }],
}

const dialogTitle = computed(() => (editingId.value ? '编辑居民' : '新增居民'))

const filteredResidents = computed(() => {
  const text = keyword.value.trim().toLowerCase()
  if (!text) return residents.value
  return residents.value.filter((item) => {
    return [item.name, item.building, item.unit, item.room, item.phone]
      .filter(Boolean)
      .some((value) => String(value).toLowerCase().includes(text))
  })
})

async function loadResidents() {
  loading.value = true
  try {
    const payload = await listResidents()
    residents.value = payload.data
  } catch (error) {
    ElMessage.error(error.message || '加载居民档案失败')
  } finally {
    loading.value = false
  }
}

function openDialog() {
  resetForm()
  dialogVisible.value = true
}

function openEditDialog(resident) {
  editingId.value = resident.id
  form.name = resident.name
  form.building = resident.building
  form.unit = resident.unit
  form.room = resident.room
  form.phone = resident.phone || ''
  dialogVisible.value = true
}

function resetForm() {
  editingId.value = null
  form.name = ''
  form.building = ''
  form.unit = ''
  form.room = ''
  form.phone = ''
}

async function handleDelete(resident) {
  try {
    await ElMessageBox.confirm(
      `确认删除居民“${resident.name}”吗？删除后不再出现在签入下拉框，历史来访记录仍会保留。`,
      '删除居民',
      { type: 'warning', confirmButtonText: '确认删除', cancelButtonText: '取消' },
    )
  } catch {
    return
  }

  deletingId.value = resident.id
  try {
    await deleteResident(resident.id)
    ElMessage.success('居民档案删除成功')
    await loadResidents()
  } catch (error) {
    ElMessage.error(error.message || '删除居民档案失败')
  } finally {
    deletingId.value = null
  }
}

async function submit() {
  if (!formRef.value || submitting.value) return
  const valid = await formRef.value.validate().catch(() => false)
  if (!valid) return

  const payload = {
    name: form.name.trim(),
    building: form.building.trim(),
    unit: form.unit.trim(),
    room: form.room.trim(),
    phone: form.phone.trim(),
  }

  submitting.value = true
  try {
    if (editingId.value) {
      await updateResident({ id: editingId.value, ...payload })
      ElMessage.success('居民档案修改成功')
    } else {
      await createResident(payload)
      ElMessage.success('居民档案创建成功')
    }
    dialogVisible.value = false
    await loadResidents()
  } catch (error) {
    ElMessage.error(error.message || (editingId.value ? '修改居民档案失败' : '创建居民档案失败'))
  } finally {
    submitting.value = false
  }
}

onMounted(loadResidents)
</script>

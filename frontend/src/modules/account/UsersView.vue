<template>
  <div class="page">
    <div class="page-head">
      <div>
        <h2 class="page-title">用户管理</h2>
        <p class="page-tip">系统只保留默认管理员 admin，其他账号只能是门岗；管理员可以新增、编辑和删除门岗。</p>
      </div>
      <el-button :loading="loading" @click="loadUsers">刷新</el-button>
    </div>

    <section class="panel">
      <div class="panel-header">
        <h3 class="panel-title">用户列表</h3>
        <el-button type="primary" @click="openDialog">新增门岗</el-button>
      </div>
      <el-table v-loading="loading" :data="users" stripe>
        <el-table-column prop="id" label="编号" width="80" />
        <el-table-column prop="username" label="用户名" min-width="140" />
        <el-table-column label="角色" width="110">
          <template #default="{ row }">
            <el-tag :type="row.role === 'admin' ? 'danger' : 'success'" size="small">
              {{ row.roleLabel || roleLabel(row.role) }}
            </el-tag>
          </template>
        </el-table-column>
        <el-table-column prop="createdAt" label="创建时间" min-width="180" />
        <el-table-column label="操作" width="150" fixed="right">
          <template #default="{ row }">
            <template v-if="row.role === 'guard'">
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
          </template>
        </el-table-column>
      </el-table>
    </section>

    <el-dialog v-model="dialogVisible" :title="dialogTitle" width="460px" @closed="resetForm">
      <el-form ref="formRef" :model="form" :rules="rules" label-width="72px">
        <el-form-item label="用户名" prop="username">
          <el-input v-model="form.username" placeholder="请输入用户名" maxlength="50" />
        </el-form-item>
        <el-form-item label="密码" prop="password">
          <el-input
            v-model="form.password"
            type="password"
            show-password
            :placeholder="editingId ? '留空表示不修改密码' : '至少 6 位'"
          />
        </el-form-item>
        <el-form-item label="角色">
          <el-tag type="success" size="small">门岗</el-tag>
          <span class="form-tip">新增和编辑的账号都固定为门岗，管理员只能保留默认账号 admin。</span>
        </el-form-item>
      </el-form>
      <template #footer>
        <el-button @click="dialogVisible = false">取消</el-button>
        <el-button type="primary" :loading="submitting" @click="submit">
          {{ editingId ? '保存' : '创建' }}
        </el-button>
      </template>
    </el-dialog>
  </div>
</template>

<script setup>
import { computed, onMounted, reactive, ref } from 'vue'
import { ElMessage, ElMessageBox } from 'element-plus'
import { createUser, deleteUser, listUsers, updateUser } from '../../api'
import { roleLabel } from '../../auth'

const users = ref([])
const loading = ref(false)
const dialogVisible = ref(false)
const submitting = ref(false)
const deletingId = ref(null)
const editingId = ref(null)
const formRef = ref(null)

const form = reactive({
  username: '',
  password: '',
})

const dialogTitle = computed(() => (editingId.value ? '编辑门岗' : '新增门岗'))

const rules = {
  username: [{ required: true, message: '请输入用户名', trigger: 'blur' }],
  password: [
    {
      validator: (rule, value, callback) => {
        if (!editingId.value && !value) {
          callback(new Error('请输入密码'))
          return
        }
        if (value && value.length < 6) {
          callback(new Error('密码长度至少为 6 位'))
          return
        }
        callback()
      },
      trigger: 'blur',
    },
  ],
}

async function loadUsers() {
  loading.value = true
  try {
    const payload = await listUsers()
    users.value = payload.data
  } catch (error) {
    ElMessage.error(error.message || '加载用户失败')
  } finally {
    loading.value = false
  }
}

function openDialog() {
  resetForm()
  dialogVisible.value = true
}

function openEditDialog(row) {
  editingId.value = row.id
  form.username = row.username
  form.password = ''
  dialogVisible.value = true
}

function resetForm() {
  editingId.value = null
  form.username = ''
  form.password = ''
}

async function submit() {
  if (!formRef.value || submitting.value) return
  const valid = await formRef.value.validate().catch(() => false)
  if (!valid) return

  submitting.value = true
  try {
    if (editingId.value) {
      await updateUser(editingId.value, form.username.trim(), form.password)
      ElMessage.success('门岗账号修改成功')
    } else {
      await createUser(form.username.trim(), form.password, 'guard')
      ElMessage.success('门岗账号创建成功')
    }
    dialogVisible.value = false
    await loadUsers()
  } catch (error) {
    ElMessage.error(
      error.message || (editingId.value ? '修改门岗失败' : '创建门岗失败'),
    )
  } finally {
    submitting.value = false
  }
}

async function handleDelete(row) {
  try {
    await ElMessageBox.confirm(
      `确认删除门岗账号“${row.username}”吗？删除后该账号不能再登录。`,
      '删除门岗',
      { type: 'warning', confirmButtonText: '确认删除', cancelButtonText: '取消' },
    )
  } catch {
    return
  }

  deletingId.value = row.id
  try {
    await deleteUser(row.id)
    ElMessage.success('门岗账号删除成功')
    await loadUsers()
  } catch (error) {
    ElMessage.error(error.message || '删除门岗失败')
  } finally {
    deletingId.value = null
  }
}

onMounted(loadUsers)
</script>

<template>
  <div class="page">
    <div class="page-head">
      <div>
        <h2 class="page-title">访客签入</h2>
        <p class="page-tip">填写访客信息和被访居民后完成签入；同一姓名和手机号会自动带入历史信息。</p>
      </div>
    </div>

    <div class="checkin-grid">
      <section class="panel">
        <div class="panel-header">
          <h3 class="panel-title">签入信息</h3>
          <span class="panel-subtitle">带星号的项目为必填项</span>
        </div>

        <el-form
          ref="formRef"
          :model="form"
          :rules="rules"
          label-width="96px"
          class="checkin-form"
          @submit.prevent
        >
          <el-form-item label="被访居民" prop="residentId">
            <div class="resident-cascade">
              <el-select
                v-model="form.building"
                placeholder="楼栋"
                @change="handleBuildingChange"
              >
                <el-option
                  v-for="item in buildingOptions"
                  :key="item"
                  :label="item"
                  :value="item"
                />
              </el-select>
              <el-select
                v-model="form.unit"
                placeholder="单元"
                :disabled="!form.building"
                @change="handleUnitChange"
              >
                <el-option
                  v-for="item in unitOptions"
                  :key="item"
                  :label="item"
                  :value="item"
                />
              </el-select>
              <el-select
                v-model="form.room"
                placeholder="房间号"
                :disabled="!form.unit"
                @change="handleRoomChange"
              >
                <el-option
                  v-for="item in roomOptions"
                  :key="item"
                  :label="item"
                  :value="item"
                />
              </el-select>
            </div>
            <div class="field-hint">按楼栋 → 单元 → 房间号选择，不显示居民姓名。</div>
          </el-form-item>
          <el-form-item label="访客姓名" prop="visitorName">
            <el-input
              v-model="form.visitorName"
              placeholder="请输入访客姓名"
              maxlength="50"
              @blur="lookupProfile"
            />
          </el-form-item>
          <el-form-item label="手机号" prop="phone">
            <el-input
              v-model="form.phone"
              placeholder="请输入手机号码"
              maxlength="30"
              @blur="lookupProfile"
            />
          </el-form-item>
          <el-form-item label="所属单位" prop="company">
            <el-input v-model="form.company" placeholder="可留空" maxlength="100" />
          </el-form-item>
          <el-form-item label="车牌号" prop="licensePlate">
            <el-input
              v-model="form.licensePlate"
              placeholder="车辆驶入时填写，可留空"
              maxlength="30"
            />
          </el-form-item>
          <el-form-item label="来访事由" prop="purpose">
            <el-input
              v-model="form.purpose"
              type="textarea"
              :rows="3"
              placeholder="例如：探亲、维修、配送"
              maxlength="200"
              show-word-limit
            />
          </el-form-item>
          <el-form-item>
            <el-button type="primary" :loading="submitting" @click="submit">
              确认签入
            </el-button>
            <el-button @click="resetForm">清空</el-button>
          </el-form-item>
        </el-form>
      </section>

      <aside class="side-column">
        <section class="panel">
          <div class="panel-header">
            <h3 class="panel-title">业务规则</h3>
          </div>
          <ul class="rule-list">
            <li>访客姓名、手机号、来访事由和被访居民均须填写。</li>
            <li>同一姓名和手机号视为同一访客，自动带入单位、车牌；手动修改后会更新访客信息。</li>
            <li>同一访客已有未签离记录时不能重复签入。</li>
            <li>车牌号和单位一样是可选信息。</li>
          </ul>
        </section>

        <section class="panel">
          <div class="panel-header">
            <h3 class="panel-title">居民档案</h3>
            <el-button text :loading="loadingResidents" @click="loadResidents">
              刷新
            </el-button>
          </div>
          <el-alert
            v-if="!loadingResidents && residents.length === 0"
            title="当前没有居民档案，请联系管理员先添加居民。"
            type="warning"
            :closable="false"
            show-icon
          />
          <p v-else class="side-tip">
            当前可供选择的房间共 {{ residents.length }} 条；请按楼栋、单元、房间号选择实际被访房间。
          </p>
        </section>
      </aside>
    </div>
  </div>
</template>

<script setup>
import { computed, onMounted, reactive, ref } from 'vue'
import { ElMessage } from 'element-plus'
import { checkIn, publicResidents, visitorProfile } from '../../api'

const formRef = ref(null)
const residents = ref([])
const loadingResidents = ref(false)
const submitting = ref(false)

const form = reactive({
  residentId: null,
  building: '',
  unit: '',
  room: '',
  visitorName: '',
  phone: '',
  company: '',
  licensePlate: '',
  purpose: '',
})

const rules = {
  residentId: [{ required: true, message: '请选择被访居民', trigger: 'change' }],
  visitorName: [{ required: true, message: '请输入访客姓名', trigger: 'blur' }],
  phone: [{ required: true, message: '请输入手机号码', trigger: 'blur' }],
  purpose: [{ required: true, message: '请输入来访事由', trigger: 'blur' }],
}

const buildingOptions = computed(() => [
  ...new Set(residents.value.map((item) => item.building)),
])

const unitOptions = computed(() => [
  ...new Set(
    residents.value
      .filter((item) => item.building === form.building)
      .map((item) => item.unit),
  ),
])

const roomOptions = computed(() => [
  ...new Set(
    residents.value
      .filter(
        (item) =>
          item.building === form.building && item.unit === form.unit,
      )
      .map((item) => item.room),
  ),
])

function handleBuildingChange() {
  form.unit = ''
  form.room = ''
  form.residentId = null
}

function handleUnitChange() {
  form.room = ''
  form.residentId = null
}

function handleRoomChange() {
  const matched = residents.value.find(
    (item) =>
      item.building === form.building &&
      item.unit === form.unit &&
      item.room === form.room,
  )
  form.residentId = matched ? matched.id : null
}

async function loadResidents() {
  loadingResidents.value = true
  try {
    const payload = await publicResidents()
    residents.value = payload.data
  } catch (error) {
    ElMessage.error(error.message || '加载居民档案失败')
  } finally {
    loadingResidents.value = false
  }
}

let profileLookupSeq = 0

async function lookupProfile() {
  const name = form.visitorName.trim()
  const phone = form.phone.trim()
  if (!name || !phone) return
  const seq = ++profileLookupSeq
  try {
    const payload = await visitorProfile(name, phone)
    if (seq !== profileLookupSeq) return
    const data = payload.data || {}
    if (data.found) {
      form.company = data.company || ''
      form.licensePlate = data.licensePlate || ''
    }
  } catch {
    // 自动填充失败不阻止用户继续填写或提交。
  }
}

function resetForm() {
  if (formRef.value) {
    formRef.value.resetFields()
  }
  form.residentId = null
  form.building = ''
  form.unit = ''
  form.room = ''
  form.visitorName = ''
  form.phone = ''
  form.company = ''
  form.licensePlate = ''
  form.purpose = ''
}

async function submit() {
  if (!formRef.value || submitting.value) return
  const valid = await formRef.value.validate().catch(() => false)
  if (!valid) return

  submitting.value = true
  try {
    const payload = await checkIn({
      residentId: form.residentId,
      visitorName: form.visitorName.trim(),
      phone: form.phone.trim(),
      company: form.company.trim(),
      licensePlate: form.licensePlate.trim(),
      purpose: form.purpose.trim(),
    })
    ElMessage.success(
      payload.data.visitorReused
        ? `签入成功，记录编号 ${payload.data.recordId}，已复用已有访客信息`
        : `签入成功，记录编号 ${payload.data.recordId}`,
    )
    resetForm()
  } catch (error) {
    ElMessage.error(error.message || '签入失败')
  } finally {
    submitting.value = false
  }
}

onMounted(loadResidents)
</script>

<style scoped>
.resident-cascade {
  display: grid;
  grid-template-columns: repeat(3, minmax(0, 1fr));
  gap: 8px;
  width: 100%;
}

.field-hint {
  margin-top: 6px;
  color: #7d8c9b;
  font-size: 12px;
}
</style>

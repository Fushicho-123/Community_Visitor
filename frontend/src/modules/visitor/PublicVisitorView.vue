<template>
  <div class="public-page">
    <header class="public-header">
      <div class="public-brand">
        <span class="public-logo">社</span>
        <div>
          <h1>社区访客登记</h1>
          <p>请填写来访信息，提交后由门岗或管理员审核</p>
        </div>
      </div>
    </header>

    <el-card class="public-card" shadow="always">
      <template v-if="sessionLoading">
        <div class="session-panel">正在验证二维码，请稍候...</div>
      </template>

      <template v-else-if="sessionError">
        <div class="session-panel session-error">
          <h2>无法打开登记页面</h2>
          <p>{{ sessionError }}</p>
          <p class="success-tip">
            请重新扫描门岗或管理员电脑屏幕上显示的二维码。
          </p>
        </div>
      </template>

      <template v-else-if="submitted">
        <div class="success-panel">
          <div class="success-icon">✓</div>
          <h2>提交成功</h2>
          <p>申请编号：<strong>#{{ submittedId }}</strong></p>
          <p class="success-tip">
            请向门岗或管理员说明已提交申请，等待审核。审核通过后才会生成正式签入记录。
          </p>
          <el-button type="primary" size="large" @click="resetAfterSuccess">
            继续登记另一位访客
          </el-button>
        </div>
      </template>

      <template v-else>
        <h2 class="form-title">访客来访登记</h2>
        <p class="form-subtitle">带 * 的项目为必填项</p>
        <el-form
          ref="formRef"
          :model="form"
          :rules="rules"
          label-position="top"
          @submit.prevent
        >
          <el-form-item label="访客姓名" prop="name">
            <el-input
              v-model="form.name"
              size="large"
              maxlength="50"
              placeholder="请输入访客姓名"
              @blur="lookupProfile"
            />
          </el-form-item>
          <el-form-item label="手机号码" prop="phone">
            <el-input
              v-model="form.phone"
              size="large"
              maxlength="30"
              placeholder="请输入手机号码"
              @blur="lookupProfile"
            />
          </el-form-item>
          <el-form-item label="工作单位/公司">
            <el-input
              v-model="form.company"
              size="large"
              maxlength="100"
              placeholder="可留空"
            />
          </el-form-item>
          <el-form-item label="车牌号">
            <el-input
              v-model="form.licensePlate"
              size="large"
              maxlength="30"
              placeholder="车辆驶入时填写，可留空"
            />
          </el-form-item>
          <el-form-item label="来访事由" prop="purpose">
            <el-input
              v-model="form.purpose"
              type="textarea"
              :rows="2"
              maxlength="100"
              show-word-limit
              placeholder="例如：探亲、送货、维修"
            />
          </el-form-item>
          <el-form-item label="被访居民" prop="residentId">
            <div class="resident-cascade">
              <el-select
                v-model="form.building"
                size="large"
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
                size="large"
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
                size="large"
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
            <div class="field-hint">
              按楼栋 → 单元 → 房间号选择，不显示居民姓名。
              <el-button link type="primary" @click="refreshResidents">刷新列表</el-button>
            </div>
          </el-form-item>
          <el-form-item label="验证码" prop="captchaCode">
            <div class="captcha-row">
              <el-input
                v-model="form.captchaCode"
                size="large"
                maxlength="4"
                placeholder="请输入右侧验证码"
                autocomplete="off"
              />
              <button
                type="button"
                class="captcha-image-button"
                :disabled="captchaLoading"
                aria-label="刷新验证码"
                @click="refreshCaptcha"
              >
                <img
                  v-if="captchaImage"
                  class="captcha-image"
                  :src="captchaImage"
                  alt="图形验证码"
                />
                <span v-else class="captcha-placeholder">
                  {{ captchaLoading ? '加载中' : '点击重试' }}
                </span>
              </button>
            </div>
            <div class="captcha-hint">看不清？点击图片换一张</div>
          </el-form-item>
          <el-button
            class="submit-button"
            type="primary"
            size="large"
            :loading="submitting"
            :disabled="captchaLoading"
            @click="handleSubmit"
          >
            提交登记申请
          </el-button>
        </el-form>
      </template>
    </el-card>

    <p class="public-footer">提交后请等待门岗或管理员审核，签退请到电脑端办理。</p>
  </div>
</template>

<script setup>
import { computed, onMounted, reactive, ref } from 'vue'
import { useRoute } from 'vue-router'
import { ElMessage } from 'element-plus'
import {
  exchangeQrToken,
  getCaptcha,
  publicResidents,
  publicVisitorProfile,
  submitVisitorRequest,
} from '../../api'

const route = useRoute()
const formRef = ref(null)
const residents = ref([])
const submitting = ref(false)
const submitted = ref(false)
const submittedId = ref(null)
const sessionLoading = ref(true)
const sessionError = ref('')
const formToken = ref('')
const captchaLoading = ref(false)
const captcha = reactive({
  id: '',
  svg: '',
})
const form = reactive({
  name: '',
  phone: '',
  company: '',
  licensePlate: '',
  purpose: '',
  building: '',
  unit: '',
  room: '',
  residentId: '',
  captchaCode: '',
})

const rules = {
  name: [{ required: true, message: '请输入访客姓名', trigger: 'blur' }],
  phone: [{ required: true, message: '请输入手机号码', trigger: 'blur' }],
  purpose: [{ required: true, message: '请输入来访事由', trigger: 'blur' }],
  residentId: [{ required: true, message: '请选择被访居民', trigger: 'change' }],
  captchaCode: [{ required: true, message: '请输入验证码', trigger: 'blur' }],
}

const captchaImage = computed(() => {
  if (!captcha.svg) return ''
  return `data:image/svg+xml;charset=utf-8,${encodeURIComponent(captcha.svg)}`
})

async function refreshCaptcha() {
  captchaLoading.value = true
  try {
    const payload = await getCaptcha()
    captcha.id = payload.data.captchaId
    captcha.svg = payload.data.svg
  } catch (error) {
    captcha.id = ''
    captcha.svg = ''
    ElMessage.error(error.message || '验证码加载失败')
  } finally {
    captchaLoading.value = false
  }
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
  form.residentId = ''
}

function handleUnitChange() {
  form.room = ''
  form.residentId = ''
}

function handleRoomChange() {
  const matched = residents.value.find(
    (item) =>
      item.building === form.building &&
      item.unit === form.unit &&
      item.room === form.room,
  )
  form.residentId = matched ? matched.id : ''
}

async function refreshResidents() {
  try {
    const payload = await publicResidents()
    residents.value = payload.data
    if (form.residentId) {
      const matched = residents.value.find(
        (item) =>
          item.building === form.building &&
          item.unit === form.unit &&
          item.room === form.room,
      )
      if (!matched) {
        form.residentId = ''
      }
    }
  } catch (error) {
    ElMessage.error(error.message || '居民列表加载失败')
  }
}

let profileLookupSeq = 0

async function lookupProfile() {
  const name = form.name.trim()
  const phone = form.phone.trim()
  if (!name || !phone || !formToken.value) return
  const seq = ++profileLookupSeq
  try {
    const payload = await publicVisitorProfile({
      formToken: formToken.value,
      name,
      phone,
    })
    if (seq !== profileLookupSeq) return
    const data = payload.data || {}
    if (data.found) {
      form.company = data.company || ''
      form.licensePlate = data.licensePlate || ''
    }
  } catch (error) {
    if ((error.message || '').includes('二维码')) {
      sessionError.value =
        error.message || '访客登记二维码已过期，请重新扫描门岗屏幕上的二维码'
    }
  }
}

async function handleSubmit() {
  if (!formRef.value || submitting.value) return
  const valid = await formRef.value.validate().catch(() => false)
  if (!valid) return
  if (!captcha.id) {
    ElMessage.error('验证码尚未加载，请点击图片重试')
    await refreshCaptcha()
    return
  }

  submitting.value = true
  try {
    const payload = await submitVisitorRequest({
      formToken: formToken.value,
      name: form.name.trim(),
      phone: form.phone.trim(),
      company: form.company.trim(),
      licensePlate: form.licensePlate.trim(),
      purpose: form.purpose.trim(),
      residentId: form.residentId,
      captchaId: captcha.id,
      captchaCode: form.captchaCode.trim(),
    })
    submittedId.value = payload.data.requestId
    submitted.value = true
  } catch (error) {
    if ((error.message || '').includes('二维码')) {
      sessionError.value =
        error.message || '访客登记二维码已过期，请重新扫描门岗屏幕上的二维码'
      return
    }
    ElMessage.error(error.message || '提交失败')
    form.captchaCode = ''
    await refreshCaptcha()
  } finally {
    submitting.value = false
  }
}

async function resetAfterSuccess() {
  submitted.value = false
  submittedId.value = null
  form.name = ''
  form.phone = ''
  form.company = ''
  form.licensePlate = ''
  form.purpose = ''
  form.building = ''
  form.unit = ''
  form.room = ''
  form.residentId = ''
  form.captchaCode = ''
  await Promise.all([refreshResidents(), refreshCaptcha()])
}

async function initializeFromQr() {
  sessionLoading.value = true
  sessionError.value = ''
  const qrToken = route.query.qrToken
  if (!qrToken) {
    sessionError.value = '请扫描门岗或管理员电脑屏幕上的访客二维码'
    sessionLoading.value = false
    return
  }
  try {
    const payload = await exchangeQrToken(String(qrToken))
    formToken.value = payload.data.formToken || ''
    if (!formToken.value) {
      throw new Error('二维码会话创建失败')
    }
    await Promise.all([refreshResidents(), refreshCaptcha()])
  } catch (error) {
    sessionError.value =
      error.message || '二维码已过期或无效，请重新扫描门岗屏幕上的二维码'
  } finally {
    sessionLoading.value = false
  }
}

onMounted(initializeFromQr)
</script>

<style scoped>
.public-page {
  min-height: 100vh;
  padding: 22px 14px 34px;
  background:
    radial-gradient(circle at 100% 0%, rgba(47, 108, 160, 0.15), transparent 32%),
    linear-gradient(180deg, #eef5fb 0%, #f7f9fc 50%, #eef4fa 100%);
}

.public-header {
  max-width: 560px;
  margin: 0 auto 16px;
}

.public-brand {
  display: flex;
  align-items: center;
  gap: 12px;
}

.public-logo {
  display: inline-flex;
  align-items: center;
  justify-content: center;
  width: 46px;
  height: 46px;
  border-radius: 14px;
  background: #15324f;
  color: #fff;
  font-size: 21px;
  font-weight: 700;
}

.public-brand h1 {
  margin: 0;
  color: #18324a;
  font-size: 22px;
  letter-spacing: 1px;
}

.public-brand p {
  margin: 4px 0 0;
  color: #6d7d8e;
  font-size: 12px;
}

.public-card {
  max-width: 560px;
  margin: 0 auto;
  border: none;
  border-radius: 16px;
}

.public-card :deep(.el-card__body) {
  padding: 22px 18px 24px;
}

.form-title {
  margin: 0 0 4px;
  color: #1d3449;
  font-size: 20px;
}

.form-subtitle {
  margin: 0 0 18px;
  color: #8a96a3;
  font-size: 12px;
}

.field-hint {
  margin-top: 4px;
  color: #8a96a3;
  font-size: 12px;
}

.resident-cascade {
  display: grid;
  grid-template-columns: repeat(3, minmax(0, 1fr));
  gap: 8px;
  width: 100%;
}

.submit-button {
  width: 100%;
  margin-top: 4px;
}

.public-footer {
  max-width: 560px;
  margin: 18px auto 0;
  color: #7d8c9b;
  font-size: 12px;
  line-height: 1.7;
  text-align: center;
}

.success-panel {
  padding: 20px 4px 12px;
  text-align: center;
}

.session-panel {
  padding: 28px 10px;
  color: #516171;
  font-size: 14px;
  line-height: 1.8;
  text-align: center;
}

.session-error {
  color: #a23b2a;
}

.session-error h2 {
  margin: 0 0 10px;
  color: #a23b2a;
  font-size: 21px;
}

.success-icon {
  display: inline-flex;
  align-items: center;
  justify-content: center;
  width: 62px;
  height: 62px;
  margin-bottom: 16px;
  border-radius: 50%;
  background: #e7f7ee;
  color: #1f9d61;
  font-size: 34px;
  font-weight: 700;
}

.success-panel h2 {
  margin: 0 0 12px;
  color: #1d3449;
  font-size: 24px;
}

.success-panel p {
  margin: 6px 0;
  color: #516171;
  font-size: 14px;
}

.success-tip {
  padding: 0 10px 18px;
  line-height: 1.7;
}

@media (max-width: 480px) {
  .public-page {
    padding-top: 16px;
  }

  .public-brand h1 {
    font-size: 20px;
  }
}
</style>

<template>
  <div class="auth-page">
    <section class="auth-intro">
      <div class="intro-brand">
        <span class="brand-mark">社</span>
        <span>COMMUNITY VISITOR</span>
      </div>
      <div class="intro-kicker">C++ · SQLite · Vue 3</div>
      <h1 class="intro-title">注册账号<br />开始使用</h1>
      <p class="intro-subtitle">
        注册后默认获得门岗权限，可以办理访客签入、签离、当前在访和历史记录查询。系统只保留默认管理员 admin，公开注册只能创建门岗。
      </p>
      <div class="intro-points">
        <div class="intro-point">
          <span class="intro-dot"></span>
          <span>用户名密码注册</span>
        </div>
        <div class="intro-point">
          <span class="intro-dot"></span>
          <span>图形验证码保护</span>
        </div>
        <div class="intro-point">
          <span class="intro-dot"></span>
          <span>注册后可使用门岗业务功能</span>
        </div>
      </div>
    </section>

    <section class="auth-form-wrap">
      <el-card class="auth-card" shadow="always">
        <h2 class="auth-card-title">注册</h2>
        <p class="auth-card-subtitle">注册后默认获得门岗权限</p>

        <el-form
          ref="formRef"
          :model="form"
          :rules="rules"
          class="auth-form"
          label-position="top"
          @submit.prevent
        >
          <el-form-item label="用户名" prop="username">
            <el-input
              v-model="form.username"
              size="large"
              placeholder="请输入用户名"
              autocomplete="username"
              maxlength="50"
            />
          </el-form-item>
          <el-form-item label="密码" prop="password">
            <el-input
              v-model="form.password"
              size="large"
              type="password"
              show-password
              placeholder="至少 6 位"
              autocomplete="new-password"
            />
          </el-form-item>
          <el-form-item label="确认密码" prop="confirmPassword">
            <el-input
              v-model="form.confirmPassword"
              size="large"
              type="password"
              show-password
              placeholder="请再次输入密码"
              autocomplete="new-password"
            />
          </el-form-item>
          <el-form-item label="验证码" prop="captchaCode">
            <div class="captcha-row">
              <el-input
                v-model="form.captchaCode"
                size="large"
                maxlength="4"
                placeholder="请输入右侧验证码"
                autocomplete="off"
                @keyup.enter="handleSubmit"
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
            class="auth-submit"
            type="primary"
            size="large"
            :loading="loading"
            @click="handleSubmit"
          >
            注册
          </el-button>
        </el-form>

        <div class="auth-switch">
          已有账号？
          <router-link :to="{ name: 'login' }">返回登录</router-link>
        </div>
        <p class="auth-note">注册成功后请返回登录页，使用新账号登录。</p>
      </el-card>
    </section>
  </div>
</template>

<script setup>
import { computed, onMounted, reactive, ref } from 'vue'
import { useRouter } from 'vue-router'
import { ElMessage } from 'element-plus'
import { getCaptcha, register } from '../../api'

const router = useRouter()
const formRef = ref(null)
const loading = ref(false)
const captchaLoading = ref(false)
const captcha = reactive({
  id: '',
  svg: '',
})
const form = reactive({
  username: '',
  password: '',
  confirmPassword: '',
  captchaCode: '',
})

function validateConfirm(rule, value, callback) {
  if (!value) {
    callback(new Error('请再次输入密码'))
  } else if (value !== form.password) {
    callback(new Error('两次输入的密码不一致'))
  } else {
    callback()
  }
}

const rules = {
  username: [
    { required: true, message: '请输入用户名', trigger: 'blur' },
    { min: 2, message: '用户名至少 2 位', trigger: 'blur' },
  ],
  password: [
    { required: true, message: '请输入密码', trigger: 'blur' },
    { min: 6, message: '密码长度至少为 6 位', trigger: 'blur' },
  ],
  confirmPassword: [{ validator: validateConfirm, trigger: 'blur' }],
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

async function handleSubmit() {
  if (!formRef.value || loading.value) return
  const valid = await formRef.value.validate().catch(() => false)
  if (!valid) return
  if (!captcha.id) {
    ElMessage.error('验证码尚未加载，请点击图片重试')
    await refreshCaptcha()
    return
  }

  loading.value = true
  try {
    await register(
      form.username.trim(),
      form.password,
      captcha.id,
      form.captchaCode.trim(),
    )
    ElMessage.success('注册成功，请使用新账号登录')
    router.replace({
      name: 'login',
      query: { username: form.username.trim() },
    })
  } catch (error) {
    ElMessage.error(error.message || '注册失败')
    form.captchaCode = ''
    await refreshCaptcha()
  } finally {
    loading.value = false
  }
}

onMounted(refreshCaptcha)
</script>

<template>
  <div class="auth-page">
    <section class="auth-intro">
      <div class="intro-brand">
        <span class="brand-mark">社</span>
        <span>COMMUNITY VISITOR</span>
      </div>
      <div class="intro-kicker">C++ · SQLite · Vue 3</div>
      <h1 class="intro-title">社区访客登记<br />管理系统</h1>
      <p class="intro-subtitle">
        在原控制台版本的基础上整合 Web 操作界面，支持账号注册、图形验证码登录、居民档案、访客签入签离、黑名单和统计报表。
      </p>
      <div class="intro-points">
        <div class="intro-point">
          <span class="intro-dot"></span>
          <span>账号注册、登录与图形验证码校验</span>
        </div>
        <div class="intro-point">
          <span class="intro-dot"></span>
          <span>管理员与门岗分角色使用</span>
        </div>
        <div class="intro-point">
          <span class="intro-dot"></span>
          <span>SQLite 持久化居民、访客和来访记录</span>
        </div>
      </div>
    </section>

    <section class="auth-form-wrap">
      <el-card class="auth-card" shadow="always">
        <h2 class="auth-card-title">登录</h2>
        <p class="auth-card-subtitle">欢迎回到社区访客登记管理系统</p>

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
              @keyup.enter="handleSubmit"
            />
          </el-form-item>
          <el-form-item label="密码" prop="password">
            <el-input
              v-model="form.password"
              size="large"
              type="password"
              show-password
              placeholder="请输入密码"
              autocomplete="current-password"
              @keyup.enter="handleSubmit"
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
            登录
          </el-button>
        </el-form>

        <div class="auth-switch">
          还没有账号？
          <router-link :to="{ name: 'register' }">立即注册</router-link>
        </div>
        <div class="demo-account">
          演示账号：管理员 admin / admin123，门岗 guard / guard123
        </div>
        <p class="auth-note">新注册账号默认门岗权限；系统只保留默认管理员 admin，其他新增账号都是门岗。</p>
      </el-card>
    </section>
  </div>
</template>

<script setup>
import { computed, onMounted, reactive, ref } from 'vue'
import { useRoute, useRouter } from 'vue-router'
import { ElMessage } from 'element-plus'
import { getCaptcha, login } from '../../api'
import { auth } from '../../auth'

const router = useRouter()
const route = useRoute()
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
  captchaCode: '',
})

const rules = {
  username: [{ required: true, message: '请输入用户名', trigger: 'blur' }],
  password: [{ required: true, message: '请输入密码', trigger: 'blur' }],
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
    const payload = await login(
      form.username.trim(),
      form.password,
      captcha.id,
      form.captchaCode.trim(),
    )
    auth.setSession(payload.data.token, payload.data.user)
    ElMessage.success('登录成功')
    router.replace({ name: 'home' })
  } catch (error) {
    ElMessage.error(error.message || '登录失败')
    form.captchaCode = ''
    await refreshCaptcha()
  } finally {
    loading.value = false
  }
}

onMounted(async () => {
  if (typeof route.query.username === 'string') {
    form.username = route.query.username
  }
  await refreshCaptcha()
})
</script>

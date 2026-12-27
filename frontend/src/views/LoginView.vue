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
        从账号注册、登录到管理页面，验证前端、C++ 后端与 SQLite 数据层能够正常衔接。
      </p>
      <div class="intro-points">
        <div class="intro-point">
          <span class="intro-dot"></span>
          <span>账号注册、登录与退出</span>
        </div>
        <div class="intro-point">
          <span class="intro-dot"></span>
          <span>SQLite 本地持久化用户数据</span>
        </div>
        <div class="intro-point">
          <span class="intro-dot"></span>
          <span>Vue 3 + Element Plus 管理界面</span>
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
        <div class="demo-account">演示账号：admin / admin123</div>
      </el-card>
    </section>
  </div>
</template>

<script setup>
import { onMounted, reactive, ref } from 'vue'
import { useRoute, useRouter } from 'vue-router'
import { ElMessage } from 'element-plus'
import { login } from '../api'
import { auth } from '../auth'

const router = useRouter()
const route = useRoute()
const formRef = ref(null)
const loading = ref(false)
const form = reactive({
  username: '',
  password: '',
})

const rules = {
  username: [
    { required: true, message: '请输入用户名', trigger: 'blur' },
  ],
  password: [
    { required: true, message: '请输入密码', trigger: 'blur' },
  ],
}

async function handleSubmit() {
  if (!formRef.value || loading.value) return
  const valid = await formRef.value.validate().catch(() => false)
  if (!valid) return

  loading.value = true
  try {
    const payload = await login(form.username.trim(), form.password)
    auth.setSession(payload.data.token, payload.data.user)
    ElMessage.success('登录成功')
    router.replace({ name: 'home' })
  } catch (error) {
    ElMessage.error(error.message || '登录失败')
  } finally {
    loading.value = false
  }
}

onMounted(() => {
  if (typeof route.query.username === 'string') {
    form.username = route.query.username
  }
})
</script>

<template>
  <div class="auth-page">
    <section class="auth-intro">
      <div class="intro-brand">
        <span class="brand-mark">社</span>
        <span>COMMUNITY VISITOR</span>
      </div>
      <div class="intro-kicker">CREATE ACCOUNT</div>
      <h1 class="intro-title">创建你的账号</h1>
      <p class="intro-subtitle">
        注册信息会写入 SQLite 的 users 表；注册完成后返回登录页，即可验证账号是否保存成功。
      </p>
      <div class="intro-points">
        <div class="intro-point">
          <span class="intro-dot"></span>
          <span>新账号默认角色为普通用户</span>
        </div>
        <div class="intro-point">
          <span class="intro-dot"></span>
          <span>用户名需为 3-20 位字母、数字或下划线</span>
        </div>
        <div class="intro-point">
          <span class="intro-dot"></span>
          <span>密码长度至少 6 位</span>
        </div>
      </div>
    </section>

    <section class="auth-form-wrap">
      <el-card class="auth-card" shadow="always">
        <h2 class="auth-card-title">注册</h2>
        <p class="auth-card-subtitle">注册后请返回登录</p>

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
              placeholder="3-20 位字母、数字或下划线"
              autocomplete="username"
            />
          </el-form-item>
          <el-form-item label="密码" prop="password">
            <el-input
              v-model="form.password"
              size="large"
              type="password"
              show-password
              placeholder="至少 6 位密码"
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
            注册
          </el-button>
        </el-form>

        <div class="auth-switch">
          已有账号？
          <router-link :to="{ name: 'login' }">返回登录</router-link>
        </div>
      </el-card>
    </section>
  </div>
</template>

<script setup>
import { reactive, ref } from 'vue'
import { useRouter } from 'vue-router'
import { ElMessage } from 'element-plus'
import { register } from '../api'

const router = useRouter()
const formRef = ref(null)
const loading = ref(false)
const form = reactive({
  username: '',
  password: '',
  confirmPassword: '',
})

function validateConfirmPassword(rule, value, callback) {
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
    {
      pattern: /^[A-Za-z0-9_]{3,20}$/,
      message: '用户名需为 3-20 位字母、数字或下划线',
      trigger: 'blur',
    },
  ],
  password: [
    { required: true, message: '请输入密码', trigger: 'blur' },
    { min: 6, max: 64, message: '密码长度需为 6-64 位', trigger: 'blur' },
  ],
  confirmPassword: [
    { required: true, message: '请再次输入密码', trigger: 'blur' },
    { validator: validateConfirmPassword, trigger: 'blur' },
  ],
}

async function handleSubmit() {
  if (!formRef.value || loading.value) return
  const valid = await formRef.value.validate().catch(() => false)
  if (!valid) return

  loading.value = true
  try {
    await register(form.username.trim(), form.password)
    ElMessage.success('注册成功，请登录')
    router.push({
      name: 'login',
      query: { username: form.username.trim() },
    })
  } catch (error) {
    ElMessage.error(error.message || '注册失败')
  } finally {
    loading.value = false
  }
}
</script>

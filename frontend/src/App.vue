<template>
  <router-view />
</template>

<script setup>
import { onMounted } from 'vue'
import { useRouter } from 'vue-router'
import { auth } from './auth'
import { me } from './api'

const router = useRouter()

onMounted(async () => {
  if (!auth.token) return
  try {
    const payload = await me()
    auth.setUser(payload.data)
  } catch {
    auth.clearSession()
    router.replace({ name: 'login' })
  }
})
</script>

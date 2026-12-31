<template>
  <div class="page">
    <section class="welcome-card">
      <div>
        <div class="welcome-kicker">COMMUNITY VISITOR</div>
        <h2 class="welcome-title">你好，{{ auth.user ? auth.user.username : '' }}</h2>
        <p class="welcome-text">
          当前身份为{{ roleLabel(auth.user && auth.user.role) }}。{{
            isAdmin ? '可以管理用户账号、查看账号信息和修改密码。' : '可以查看账号信息并修改本人密码。'
          }}
        </p>
      </div>
    </section>

    <section class="stat-grid">
      <div class="stat-card">
        <div class="stat-label">当前账号</div>
        <div class="stat-value">{{ auth.user ? auth.user.username : '-' }}</div>
        <div class="stat-note">登录账号</div>
      </div>
      <div class="stat-card">
        <div class="stat-label">当前角色</div>
        <div class="stat-value">{{ roleLabel(auth.user && auth.user.role) }}</div>
        <div class="stat-note">{{ isAdmin ? '可管理用户账号' : '可修改本人密码' }}</div>
      </div>
    </section>
  </div>
</template>

<script setup>
import { computed } from 'vue'
import { auth, roleLabel } from '../../auth'

const isAdmin = computed(() => auth.user && auth.user.role === 'admin')
</script>

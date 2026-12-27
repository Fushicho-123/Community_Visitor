<template>
  <div class="home-page">
    <div class="home-panel">
      <el-empty description="暂无内容" :image-size="120" />
      <p class="home-tip">登录成功。后续业务模块可以在这里接入。</p>
    </div>
  </div>
</template>

<style scoped>
.home-page {
  display: flex;
  align-items: center;
  justify-content: center;
  min-height: calc(100vh - 60px - 48px);
}

.home-panel {
  width: 100%;
  padding: 56px 24px;
  border-radius: 10px;
  background: #fff;
  text-align: center;
}

.home-tip {
  margin: 4px 0 0;
  color: #8f9bab;
  font-size: 13px;
}
</style>

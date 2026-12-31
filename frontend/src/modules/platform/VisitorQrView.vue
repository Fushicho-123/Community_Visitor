<template>
  <div class="page">
    <div class="page-head">
      <div>
        <h2 class="page-title">访客二维码</h2>
        <p class="page-tip">
          手机与电脑连接同一局域网（Windows 移动热点、手机热点或同一 Wi-Fi）后扫描二维码；
          当前只支持同一局域网访问，其他网络或公网上的手机不能直接扫码。
        </p>
      </div>
      <div class="page-actions">
        <el-button :disabled="!targetUrl" @click="openLocalVerification">
          电脑上打开验证
        </el-button>
        <el-button :loading="loading" @click="refreshNow">刷新二维码</el-button>
      </div>
    </div>

    <el-alert
      v-if="bindWarning"
      class="bind-warning"
      type="warning"
      :closable="false"
      show-icon
      title="当前服务只监听本机，手机无法访问"
      :description="bindWarning"
    />

    <section class="panel qr-panel">
      <div class="qr-left">
        <div class="qr-field">
          <label>选择手机要访问的电脑地址</label>
          <el-select
            v-model="selectedAddress"
            :disabled="addresses.length === 0"
            placeholder="请选择移动热点地址"
            style="width: 100%"
          >
            <el-option
              v-for="item in addresses"
              :key="item.name + '-' + item.address"
              :label="`${item.address}（${item.name}）`"
              :value="item.address"
            />
          </el-select>
          <p class="field-hint">
            地址会自动读取当前电脑的局域网 IPv4 地址，换电脑或换热点后点击“刷新二维码”即可更新；
            不要选择 127.0.0.1。
          </p>
        </div>
        <div class="url-box">
          <span>手机访问地址</span>
          <strong>{{ targetUrl || '暂无可用地址' }}</strong>
        </div>
        <el-alert
          v-if="addresses.length === 0"
          type="info"
          :closable="false"
          show-icon
          title="未检测到可用的局域网 IPv4 地址"
          description="请先开启 Windows 移动热点，再点击右上角“刷新地址”。"
        />
      </div>

      <div class="qr-right">
        <div class="qr-frame">
          <img v-if="qrDataUrl" :src="qrDataUrl" alt="访客登记二维码" />
          <div v-else class="qr-empty">暂无二维码</div>
        </div>
        <p class="qr-caption">手机扫码填写来访登记申请 · 每 10 秒自动刷新</p>
      </div>
    </section>

    <section class="panel">
      <div class="panel-header">
        <h3 class="panel-title">同一局域网操作步骤</h3>
        <span class="panel-subtitle">Windows 移动热点、手机热点或同一 Wi-Fi 均可</span>
      </div>
      <ol class="steps">
        <li>
          以局域网监听方式启动程序：
          <code>build\visitor.exe --host 0.0.0.0 --port 8080</code>
        </li>
        <li>让手机和电脑连接同一个网络：可用 Windows 移动热点、手机热点，或同一路由器 Wi-Fi。</li>
        <li>回到本页点击“刷新二维码”，选择当前正在使用的网卡地址；地址不是写死的。</li>
        <li>手机扫描二维码，填写访客信息并提交；电脑端在“访客申请审核”页面审核。</li>
        <li>不想用手机时，可点击“电脑上打开验证”，用同一地址在电脑浏览器打开登记页提交，验证审核流程。</li>
        <li>审核通过后由管理员或门岗在“当前在访”页面办理签退。</li>
      </ol>
      <el-alert
        type="info"
        :closable="false"
        show-icon
        title="首次启动可能弹出 Windows 防火墙提示"
        description="请允许程序在专用/专用网络（移动热点）上通信，否则手机可能打不开二维码页面。"
      />
    </section>
  </div>
</template>

<script setup>
import { computed, onMounted, onUnmounted, ref, watch } from 'vue'
import { ElMessage } from 'element-plus'
import QRCode from 'qrcode'
import { networkInfo, visitorQrToken } from '../../api'

const loading = ref(false)
const addresses = ref([])
const selectedAddress = ref('')
const bindHost = ref('')
const port = ref('')
const qrDataUrl = ref('')
const qrToken = ref('')
let qrTimer = null

const targetUrl = computed(() => {
  if (!selectedAddress.value || !qrToken.value) return ''
  const effectivePort = port.value || window.location.port || '8080'
  return `http://${selectedAddress.value}:${effectivePort}/#/visitor?qrToken=${encodeURIComponent(qrToken.value)}`
})

const bindWarning = computed(() => {
  if (bindHost.value && bindHost.value !== '0.0.0.0') {
    return `当前监听地址是 ${bindHost.value}。请关闭旧服务，再用 --host 0.0.0.0 重新启动。`
  }
  return ''
})

function chooseDefaultAddress(list) {
  if (!list.length) {
    selectedAddress.value = ''
    return
  }
  const hotspot = list.find(
    (item) =>
      item.address === '192.168.137.1' ||
      /移动热点|Local Area Connection\*|本地连接\*|Wi-Fi Direct/i.test(item.name),
  )
  if (hotspot) {
    selectedAddress.value = hotspot.address
    return
  }
  const currentHost = window.location.hostname
  const sameHost = list.find((item) => item.address === currentHost)
  selectedAddress.value = sameHost ? sameHost.address : list[0].address
}

async function loadNetwork() {
  loading.value = true
  try {
    const payload = await networkInfo()
    const data = payload.data || {}
    addresses.value = data.addresses || []
    bindHost.value = data.bindHost || ''
    port.value = data.port || ''
    const previousAddress = selectedAddress.value
    const stillAvailable = addresses.value.some(
      (item) => item.address === previousAddress,
    )
    if (!previousAddress || !stillAvailable) {
      chooseDefaultAddress(addresses.value)
    }
  } catch (error) {
    ElMessage.error(error.message || '获取网络地址失败')
  } finally {
    loading.value = false
  }
}

async function refreshQrToken() {
  try {
    const payload = await visitorQrToken()
    const data = payload.data || {}
    if (data.token) {
      qrToken.value = data.token
    }
  } catch (error) {
    qrToken.value = ''
    ElMessage.error(error.message || '刷新二维码令牌失败')
  }
}

async function refreshNow() {
  await Promise.all([loadNetwork(), refreshQrToken()])
}

function openLocalVerification() {
  if (!targetUrl.value) {
    ElMessage.warning('暂无可用地址')
    return
  }
  window.open(targetUrl.value, '_blank', 'noopener')
}

async function renderQr() {
  if (!targetUrl.value) {
    qrDataUrl.value = ''
    return
  }
  try {
    qrDataUrl.value = await QRCode.toDataURL(targetUrl.value, {
      width: 280,
      margin: 1,
      color: { dark: '#15324f', light: '#ffffff' },
    })
  } catch {
    qrDataUrl.value = ''
  }
}

watch(targetUrl, renderQr)
onMounted(async () => {
  await refreshNow()
  qrTimer = window.setInterval(refreshQrToken, 10000)
})
onUnmounted(() => {
  if (qrTimer) {
    window.clearInterval(qrTimer)
    qrTimer = null
  }
})
</script>

<style scoped>
.bind-warning {
  margin-bottom: 16px;
}

.page-actions {
  display: flex;
  gap: 8px;
  flex-wrap: wrap;
}

.qr-panel {
  display: flex;
  align-items: center;
  justify-content: center;
  gap: 48px;
  padding: 32px 24px;
}

.qr-left {
  flex: 1;
  max-width: 520px;
}

.qr-field label {
  display: block;
  margin-bottom: 8px;
  color: #33475b;
  font-size: 13px;
  font-weight: 600;
}

.field-hint {
  margin: 8px 0 0;
  color: #7a8794;
  font-size: 12px;
  line-height: 1.6;
}

.url-box {
  margin-top: 20px;
  padding: 14px 16px;
  border: 1px dashed #b9cde0;
  border-radius: 8px;
  background: #f7fbff;
  color: #6b7c8d;
  font-size: 12px;
}

.url-box strong {
  display: block;
  margin-top: 6px;
  color: #1f4e79;
  font-size: 14px;
  word-break: break-all;
}

.qr-right {
  flex: 0 0 auto;
  text-align: center;
}

.qr-frame {
  display: flex;
  align-items: center;
  justify-content: center;
  width: 300px;
  height: 300px;
  padding: 10px;
  border: 1px solid #dce7f1;
  border-radius: 14px;
  background: #fff;
}

.qr-frame img {
  width: 100%;
  height: 100%;
  object-fit: contain;
}

.qr-empty {
  color: #94a3b3;
  font-size: 13px;
}

.qr-caption {
  margin: 12px 0 0;
  color: #617283;
  font-size: 13px;
}

.steps {
  margin: 0 0 16px;
  padding-left: 22px;
  color: #526273;
  font-size: 14px;
  line-height: 2;
}

.steps code {
  margin: 0 4px;
  padding: 2px 6px;
  border-radius: 4px;
  background: #eef4fb;
  color: #1f4e79;
}

@media (max-width: 760px) {
  .qr-panel {
    flex-direction: column;
    gap: 24px;
  }
}
</style>

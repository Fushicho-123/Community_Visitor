import QRCode from 'qrcode'
import './kiosk.css'

const qrImage = document.getElementById('qrImage')
const qrFallback = document.getElementById('qrFallback')
const qrBox = document.getElementById('qrBox')
const addressSelect = document.getElementById('addressSelect')
const addressText = document.getElementById('addressText')
const warningBox = document.getElementById('warningBox')
const refreshButton = document.getElementById('refreshButton')
const updatedText = document.getElementById('updatedText')

const state = {
  token: '',
  addresses: [],
  selectedAddress: '',
  bindHost: '',
  port: '',
  refreshing: false,
}

function chooseDefaultAddress(list) {
  if (!list.length) return ''
  const hotspot = list.find(
    (item) =>
      item.address === '192.168.137.1' ||
      /移动热点|Local Area Connection\*|本地连接\*|Wi-Fi Direct/i.test(item.name),
  )
  if (hotspot) return hotspot.address
  const currentHost = window.location.hostname
  const sameHost = list.find((item) => item.address === currentHost)
  if (sameHost) return sameHost.address
  return list[0].address
}

function targetUrl() {
  if (!state.token || !state.selectedAddress) return ''
  const effectivePort = state.port || window.location.port || '8080'
  return `http://${state.selectedAddress}:${effectivePort}/#/visitor?qrToken=${encodeURIComponent(state.token)}`
}

function showWarning(message) {
  if (!message) {
    warningBox.hidden = true
    warningBox.textContent = ''
    return
  }
  warningBox.hidden = false
  warningBox.textContent = message
}

function renderAddressControl() {
  const list = state.addresses
  addressSelect.innerHTML = ''
  if (list.length > 1) {
    addressSelect.hidden = false
    for (const item of list) {
      const option = document.createElement('option')
      option.value = item.address
      option.textContent = `${item.address}（${item.name || '网卡'}）`
      addressSelect.appendChild(option)
    }
    addressSelect.value = state.selectedAddress
  } else {
    addressSelect.hidden = true
  }

  if (!state.selectedAddress) {
    addressText.textContent = '未检测到可用局域网地址'
  } else {
    const effectivePort = state.port || window.location.port || '8080'
    addressText.textContent = `http://${state.selectedAddress}:${effectivePort}/`
  }
}

function updateWarning() {
  if (!state.addresses.length) {
    showWarning('未检测到可用的局域网 IPv4 地址，请确认手机与电脑连接同一个热点或 Wi-Fi。')
    return
  }
  if (!state.bindHost || state.bindHost === '127.0.0.1' || state.bindHost === 'localhost') {
    showWarning('当前服务只监听本机，请关闭程序后用 --host 0.0.0.0 重新启动，再刷新本页。')
    return
  }
  showWarning('')
}

async function loadNetwork() {
  const response = await fetch('/api/public/network-info', { cache: 'no-store' })
  if (!response.ok) throw new Error('读取局域网地址失败')
  const payload = await response.json()
  const data = payload.data || {}
  state.addresses = Array.isArray(data.addresses) ? data.addresses : []
  state.bindHost = data.bindHost || ''
  state.port = data.port || ''

  if (
    state.selectedAddress &&
    state.addresses.some((item) => item.address === state.selectedAddress)
  ) {
    // 保留用户手动选择的网卡地址。
  } else {
    state.selectedAddress = chooseDefaultAddress(state.addresses)
  }
  renderAddressControl()
  updateWarning()
}

async function loadToken() {
  const response = await fetch('/api/public/visitor-qr-token', { cache: 'no-store' })
  if (!response.ok) throw new Error('获取二维码令牌失败')
  const payload = await response.json()
  state.token = (payload.data && payload.data.token) || ''
}

async function renderQr() {
  const url = targetUrl()
  const warningActive = warningBox.hidden === false && warningBox.textContent.includes('--host 0.0.0.0')
  if (!url || warningActive) {
    qrImage.style.display = 'none'
    qrFallback.style.display = 'block'
    qrFallback.textContent = warningActive ? '服务未开放局域网访问' : '正在生成二维码...'
    qrBox.setAttribute('aria-label', '未生成二维码')
    return
  }

  try {
    qrImage.src = await QRCode.toDataURL(url, {
      width: 760,
      margin: 2,
      color: { dark: '#071d31', light: '#ffffff' },
    })
    qrImage.style.display = 'block'
    qrFallback.style.display = 'none'
    updatedText.textContent = `更新于 ${new Date().toLocaleTimeString('zh-CN', { hour12: false })}`
  } catch {
    qrImage.style.display = 'none'
    qrFallback.style.display = 'block'
    qrFallback.textContent = '二维码生成失败，请点击刷新'
  }
}

async function refreshAll() {
  if (state.refreshing) return
  state.refreshing = true
  try {
    await loadNetwork()
    await loadToken()
    renderQr()
  } catch {
    qrImage.style.display = 'none'
    qrFallback.style.display = 'block'
    qrFallback.textContent = '连接服务失败，请确认本机程序正在运行'
  } finally {
    state.refreshing = false
  }
}

addressSelect.addEventListener('change', () => {
  state.selectedAddress = addressSelect.value
  renderAddressControl()
  renderQr()
})

refreshButton.addEventListener('click', () => {
  refreshAll()
})

refreshAll()
window.setInterval(refreshAll, 10000)

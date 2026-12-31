import { auth } from './auth'

async function request(path, options = {}) {
  const { method = 'GET', body } = options
  const headers = {}
  if (body !== undefined) {
    headers['Content-Type'] = 'application/json'
  }
  if (auth.token) {
    headers.Authorization = `Bearer ${auth.token}`
  }

  let response
  try {
    response = await fetch(path, {
      method,
      headers,
      body: body === undefined ? undefined : JSON.stringify(body),
    })
  } catch {
    throw new Error('无法连接后端服务，请确认 C++ 程序正在运行')
  }

  let payload = {}
  try {
    payload = await response.json()
  } catch {
    payload = {}
  }

  if (!response.ok) {
    if (response.status === 401 && path !== '/api/login') {
      auth.clearSession()
      if (typeof window !== 'undefined' && window.location.hash !== '#/login') {
        window.location.hash = '#/login'
      }
    }
    const error = new Error(payload.message || `请求失败（HTTP ${response.status}）`)
    error.status = response.status
    throw error
  }
  return payload
}

export function getCaptcha() {
  return request('/api/captcha')
}

export function register(username, password, captchaId, captchaCode) {
  return request('/api/register', {
    method: 'POST',
    body: { username, password, captchaId, captchaCode },
  })
}

export function login(username, password, captchaId, captchaCode) {
  return request('/api/login', {
    method: 'POST',
    body: { username, password, captchaId, captchaCode },
  })
}

export function me() {
  return request('/api/me')
}

export function logout() {
  return request('/api/logout', { method: 'POST' })
}

export function changePassword(oldPassword, newPassword) {
  return request('/api/change-password', {
    method: 'POST',
    body: { oldPassword, newPassword },
  })
}

export function listUsers() {
  return request('/api/users')
}

export function createUser(username, password, role) {
  return request('/api/users', {
    method: 'POST',
    body: { username, password, role },
  })
}

export function updateUser(id, username, password = '') {
  return request('/api/users/update', {
    method: 'POST',
    body: { id, username, password },
  })
}

export function deleteUser(id) {
  return request('/api/users/delete', {
    method: 'POST',
    body: { id },
  })
}

export function listResidents() {
  return request('/api/residents')
}

export function createResident(resident) {
  return request('/api/residents', { method: 'POST', body: resident })
}

export function updateResident(resident) {
  return request('/api/residents/update', { method: 'POST', body: resident })
}

export function deleteResident(id) {
  return request('/api/residents/delete', { method: 'POST', body: { id } })
}

export function visitorQrToken() {
  return request('/api/visitor-qr-token')
}

export function exchangeQrToken(qrToken) {
  return request('/api/public/qr-sessions', {
    method: 'POST',
    body: { qrToken },
  })
}

export function publicResidents() {
  return request('/api/public/residents')
}

export function submitVisitorRequest(payload) {
  return request('/api/public/visitor-requests', {
    method: 'POST',
    body: payload,
  })
}

export function publicVisitorProfile(payload) {
  return request('/api/public/visitor-profile', {
    method: 'POST',
    body: payload,
  })
}

export function visitorProfile(name, phone) {
  const query = `name=${encodeURIComponent(name)}&phone=${encodeURIComponent(phone)}`
  return request(`/api/visitor-profile?${query}`)
}

export function listAbnormalEvents() {
  return request('/api/abnormal-events')
}

export function addAbnormalEvent(payload) {
  return request('/api/abnormal-events', { method: 'POST', body: payload })
}

export function updateAbnormalEvent(payload) {
  return request('/api/abnormal-events/update', {
    method: 'POST',
    body: payload,
  })
}

export function listVisitorRequests(status = 'PENDING') {
  return request(`/api/visitor-requests?status=${encodeURIComponent(status)}`)
}

export function approveVisitorRequest(id) {
  return request('/api/visitor-requests/approve', {
    method: 'POST',
    body: { id },
  })
}

export function rejectVisitorRequest(id, reason = '') {
  return request('/api/visitor-requests/reject', {
    method: 'POST',
    body: { id, reason },
  })
}

export function networkInfo() {
  return request('/api/network-info')
}

export function checkIn(payload) {
  return request('/api/visits/checkin', { method: 'POST', body: payload })
}

export function checkOut(recordId) {
  return request('/api/visits/checkout', {
    method: 'POST',
    body: { recordId },
  })
}

export function activeVisits() {
  return request('/api/visits/active')
}

export function searchHistory(keyword = '', limit = 50) {
  const query = `keyword=${encodeURIComponent(keyword)}&limit=${limit}`
  return request(`/api/visits/history?${query}`)
}

export function statistics() {
  return request('/api/reports/statistics')
}

async function downloadExport(path, filename) {
  let response
  try {
    response = await fetch(path, {
      headers: auth.token ? { Authorization: `Bearer ${auth.token}` } : {},
    })
  } catch {
    throw new Error('无法连接后端服务，请确认 C++ 程序正在运行')
  }

  if (!response.ok) {
    let payload = {}
    try {
      payload = await response.json()
    } catch {
      payload = {}
    }
    if (response.status === 401) {
      auth.clearSession()
      if (typeof window !== 'undefined' && window.location.hash !== '#/login') {
        window.location.hash = '#/login'
      }
    }
    throw new Error(payload.message || `导出失败（HTTP ${response.status}）`)
  }

  const blob = await response.blob()
  const url = URL.createObjectURL(blob)
  const link = document.createElement('a')
  link.href = url
  link.download = filename
  document.body.appendChild(link)
  link.click()
  link.remove()
  URL.revokeObjectURL(url)
}

export function downloadVisitsCsv() {
  return downloadExport('/api/export/visits.csv', 'visits_export.csv')
}

export function downloadVisitsWorkbook() {
  return downloadExport('/api/export/visits.xlsx', 'visits_export.xlsx')
}

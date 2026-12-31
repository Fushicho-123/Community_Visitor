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

export function visitorProfile(name, phone) {
  const query = `name=${encodeURIComponent(name)}&phone=${encodeURIComponent(phone)}`
  return request(`/api/visitor-profile?${query}`)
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

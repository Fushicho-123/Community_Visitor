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
    const error = new Error(payload.message || `请求失败（HTTP ${response.status}）`)
    error.status = response.status
    throw error
  }
  return payload
}

export function register(username, password) {
  return request('/api/register', { method: 'POST', body: { username, password } })
}

export function login(username, password) {
  return request('/api/login', { method: 'POST', body: { username, password } })
}

export function me() {
  return request('/api/me')
}

export function logout() {
  return request('/api/logout', { method: 'POST' })
}

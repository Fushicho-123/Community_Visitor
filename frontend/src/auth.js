import { reactive } from 'vue'

const TOKEN_KEY = 'community_visitor_token'
const USER_KEY = 'community_visitor_user'

function readStoredUser() {
  try {
    const raw = localStorage.getItem(USER_KEY)
    return raw ? JSON.parse(raw) : null
  } catch {
    return null
  }
}

export const auth = reactive({
  token: localStorage.getItem(TOKEN_KEY) || '',
  user: readStoredUser(),

  setSession(token, user) {
    this.token = token
    this.user = user
    localStorage.setItem(TOKEN_KEY, token)
    localStorage.setItem(USER_KEY, JSON.stringify(user))
  },

  setUser(user) {
    this.user = user
    localStorage.setItem(USER_KEY, JSON.stringify(user))
  },

  clearSession() {
    this.token = ''
    this.user = null
    localStorage.removeItem(TOKEN_KEY)
    localStorage.removeItem(USER_KEY)
  },
})

export function roleLabel(role) {
  if (role === 'admin') return '管理员'
  if (role === 'guard') return '门岗'
  if (role === 'user') return '普通用户'
  return role || ''
}

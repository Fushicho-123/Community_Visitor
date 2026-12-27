# Community_Visitor Web 演示

在现有 `Community_Visitor` 工程基础上做的一个可直接运行的 Web 版本：

- C++ 后端：`cpp-httplib` + `nlohmann/json` + Windows 自带 `winsqlite3.dll`
- 前端：Vue 3 + Vite + Element Plus + Vue Router
- 一个 C++ 进程同时提供 **API** 和 **前端静态页面**
- 按 F5 后自动打开 `http://127.0.0.1:8080/`

当前已经完成：

- 用户注册（默认角色 `user`）
- 用户登录 / 退出
- 登录后进入管理页面（首页暂时为空，显示“暂无内容”）
- Token 会话（内存中保存）
- 密码使用 PBKDF2-HMAC-SHA256 加盐存储（10000 轮；课程演示用，生产应换更强度数）
- SQLite 数据库 `community_visitor.db` 自动建表

## 一、直接运行

前提：Windows 10/11 x64、Visual Studio 2022（已安装“使用 C++ 的桌面开发”工作负载）。

1. 打开 `Community_Visitor.sln`
2. 选择 **Debug | x64**
3. 按 **F5**
4. 如果浏览器没有自动打开，手动访问：
   ```text
   http://127.0.0.1:8080/
   ```

默认账号：

| 角色 | 用户名 | 密码 |
|---|---|---|
| 管理员 | `admin` | `admin123` |
| 门岗 | `guard` | `guard123` |

也可以点击登录页的“立即注册”创建普通用户（`user`）。

如果不想自动打开浏览器，可以在命令行运行：

```powershell
.\x64\Debug\Community_Visitor.exe --no-open
```

## 二、验证前端与 SQLite 已接入

### 1. 看接口

浏览器访问：

```text
http://127.0.0.1:8080/api/health
```

会返回类似：

```json
{
  "code": 0,
  "message": "ok",
  "data": {
    "database": "community_visitor.db",
    "users": 2
  }
}
```

`users` 数量会随着注册增长。

### 2. 看数据库文件

成功启动后，项目根目录会生成：

```text
community_visitor.db
```

用 DB Browser for SQLite 打开该文件，可以看到：

- `users` 表
- 注册的新用户名、密码哈希、盐、角色、创建时间

注意：创建时间是 UTC 时间，因为 Windows 自带的 SQLite 没有启用 `localtime` 转换，`datetime('now','localtime')` 会返回 NULL；本工程使用 `datetime('now')`。

### 3. 验证流程

1. 点击“注册”，创建例如 `test01 / test123456`
2. 回到登录页，用 `test01 / test123456` 登录
3. 登录后页面显示首页空状态
4. 刷新页面，仍保持登录（`/api/me` 校验通过）
5. 打开 `community_visitor.db`，确认有 `test01`

## 三、目录结构

```text
community_visitor_web/
├─ Community_Visitor.sln
├─ Community_Visitor.vcxproj
├─ main.cpp                  # C++ HTTP 服务 + SQLite + 注册登录接口
├─ third_party/
│  ├─ httplib.h
│  └─ nlohmann/json.hpp
├─ www/                      # 构建后的前端静态文件（后端直接托管）
├─ frontend/                 # 前端源码
│  ├─ package.json
│  ├─ package-lock.json
│  ├─ vite.config.js
│  ├─ index.html
│  └─ src/
│     ├─ main.js
│     ├─ App.vue
│     ├─ router.js
│     ├─ api.js
│     ├─ auth.js
│     ├─ styles.css
│     ├─ layout/AdminLayout.vue
│     └─ views/
│        ├─ LoginView.vue
│        ├─ RegisterView.vue
│        └─ HomeView.vue
├─ build_frontend.ps1        # 重新构建并复制到 www
├─ .gitignore
└─ README.md
```

## 四、接口

| 方法 | 路径 | 说明 |
|---|---|---|
| GET | `/api/health` | 数据库健康检查、用户数 |
| POST | `/api/register` | 注册，JSON `{username, password}` |
| POST | `/api/login` | 登录，返回 token 和用户信息 |
| GET | `/api/me` | 当前登录用户，需要 `Authorization: Bearer <token>` |
| POST | `/api/logout` | 退出登录 |

接口统一返回：

```json
{ "code": 0, "message": "ok", "data": {} }
```

错误时 HTTP 状态码为 400/401/409/500，返回 `code` 和 `message`。

## 五、合并到现有工程

这个包使用的是你原来的：

- `Community_Visitor.sln`
- `Community_Visitor.vcxproj`
- 项目名和 GUID

如果要在现有 `E:\Community_Visitor\Community_Visitor` 中升级：

1. 保留原来的 `.git` 目录
2. 把本包内容覆盖到该目录
3. 新的项目使用 `main.cpp` 作为入口，不再编译旧的 `Test.cpp`；旧文件可以删除
4. 旧的 `sqlite_demo.db` 不再使用（新程序使用 `community_visitor.db`）
5. 打开 `Community_Visitor.sln`，Debug | x64，F5

项目文件里已经配置好：

- 附加包含目录：`third_party`
- `/utf-8`
- `ws2_32.lib`、`bcrypt.lib`、`shell32.lib`
- C++14

## 六、修改前端

`www/` 里已经放好构建结果，直接 F5 运行不需要 Node.js。只有修改前端源码并重新构建时才需要 Node.js `^20.19.0` 或 `>=22.12.0`。

前端源码在 `frontend/`。修改后可以：

```powershell
.\build_frontend.ps1
```

或手动：

```powershell
cd frontend
npm install
npm run build
cd ..
Remove-Item .\www -Recurse -Force
Copy-Item .\frontend\dist .\www -Recurse
```

开发时也可以同时运行：

```powershell
# 终端 1：先启动 C++ 后端（8080）
.\x64\Debug\Community_Visitor.exe --no-open

# 终端 2：Vite 开发服务器（5173，/api 代理到 8080）
cd frontend
npm install
npm run dev
```

访问 `http://127.0.0.1:5173`。交付时用 `www` 单进程即可。

## 七、注意

- 调试时是 console 程序，浏览器会自动打开。
- 登录 token 存在内存中，重启后端后需要重新登录。
- 登录后的首页只有“暂无内容”的空状态，这是本阶段有意为之；后续业务模块可以加在 `frontend/src/views/` 并接入新的 API。
- `.gitignore` 已忽略 `node_modules/`、`frontend/dist/`、`*.db`、VS 构建缓存；`www/` 需要提交，以便直接运行。

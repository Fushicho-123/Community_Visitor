# Community_Visitor Web 演示

可直接运行的社区访客登记管理系统 Web 骨架：

- C++ 后端：`cpp-httplib` + `nlohmann/json` + Windows 自带 `winsqlite3.dll`
- 前端：Vue 3 + Vite + Element Plus + Vue Router
- 一个 C++ 进程同时提供 API 和前端静态页面
- 按 F5 后自动打开 `http://127.0.0.1:8080/`

当前已经完成：

- 用户注册（默认角色 `user`）
- 用户登录 / 退出
- 登录后进入管理页面（首页暂时为空，显示“暂无内容”）
- Token 会话（内存中保存）
- 密码使用 PBKDF2-HMAC-SHA256 加盐存储（10000 轮，课程演示用）
- SQLite 用户表自动创建

## 一、直接运行

1. 打开 `Community_Visitor.sln`
2. 选择 **Debug | x64**
3. 按 **F5**，保持控制台窗口运行
4. 浏览器会自动打开：

```text
http://127.0.0.1:8080/
```

如果没有自动打开，手动访问该地址即可。**关闭控制台或停止调试后，页面会再次无法访问**，因为网页服务就是这个 C++ 进程。

默认账号：

| 角色 | 用户名 | 密码 |
|---|---|---|
| 管理员 | `admin` | `admin123` |
| 门岗 | `guard` | `guard123` |

也可以点击登录页的“立即注册”创建普通用户（`user`）。

```powershell
# 不自动打开浏览器时，可在项目根目录运行
.\x64\Debug\Community_Visitor.exe --no-open
```

## 二、目录结构

```text
Community_Visitor/
├─ backend/                       # C++ 后端
│  ├─ main.cpp                    # HTTP 服务、SQLite、注册登录接口
│  └─ third_party/
│     ├─ httplib.h
│     └─ nlohmann/json.hpp
├─ frontend/                      # 前端
│  ├─ dist/                       # 已构建页面（由 C++ 直接托管）
│  ├─ src/                        # Vue 源码
│  ├─ package.json
│  ├─ package-lock.json
│  ├─ vite.config.js
│  └─ index.html
├─ database/                      # 数据库
│  ├─ community_visitor.db        # 当前 Web 版注册信息
│  ├─ community_visitor.db-wal    # SQLite 运行时临时文件
│  ├─ community_visitor.db-shm
│  ├─ legacy/sqlite_demo.db       # 旧控制台演示库，不再使用
│  └─ README.md
├─ docs/                          # 说明文档
│  └─ 社区访客登记管理系统环境配置与运行说明.md
├─ scripts/
│  └─ build_frontend.ps1          # 重新构建 frontend/dist
├─ Community_Visitor.sln
├─ Community_Visitor.vcxproj
├─ Community_Visitor.vcxproj.filters
├─ README.md
└─ .gitignore
```

`Community_Visitor.vcxproj` 已配置好源文件 `backend\main.cpp`、包含目录 `backend\third_party`、`/utf-8`、`ws2_32.lib`、`bcrypt.lib`、`shell32.lib` 和 C++14。`.git`、`.vs`、`x64`、`Communit.*` 是 Git/Visual Studio 的生成目录，不是业务模块。

## 三、注册信息保存在哪里

注册信息保存在 SQLite 数据库：

```text
database\community_visitor.db
```

用 **DB Browser for SQLite** 打开这个文件，查看 `users` 表即可。主要字段：

| 字段 | 含义 |
|---|---|
| `id` | 自增用户 ID |
| `username` | 登录用户名 |
| `password_hash` | 加盐后的 PBKDF2 密码哈希，不是明文 |
| `salt` | 密码盐 |
| `role` | `admin` / `guard` / `user` |
| `created_at` | 创建时间（UTC） |

也可以直接执行 SQL：

```sql
SELECT id, username, role, created_at FROM users ORDER BY id;
```

初始有 `admin` 和 `guard`；每注册一个新账号，`users` 表就多一行。`community_visitor.db-wal` 和 `-shm` 是 SQLite 的运行时临时文件，程序运行时不要手动删除；拷贝数据库备份时最好先停止服务。旧的 `database\legacy\sqlite_demo.db` 只用于早期控制台验证，登录/注册不使用它。详细说明见 `database\README.md`。

## 四、验证前端与数据库接入

打开健康检查接口：

```text
http://127.0.0.1:8080/api/health
```

会返回类似：

```json
{
  "code": 0,
  "message": "ok",
  "data": {
    "database": "database/community_visitor.db",
    "users": 2
  }
}
```

`users` 数量会随着注册增长。这个接口会真实查询 SQLite 的 `users` 表。

注册/登录验证流程：

1. 登录页点击“立即注册”，创建例如 `test01 / test123456`
2. 返回登录页，用 `test01 / test123456` 登录
3. 进入空首页
4. 用 DB Browser 打开 `database\community_visitor.db`，确认 `users` 表中有 `test01`
5. 刷新浏览器仍保持登录；重启后端后 Token 失效，需要重新登录，但注册信息仍在数据库中

## 五、重新构建前端

`frontend/dist/` 已包含构建结果，直接 F5 运行不需要 Node.js。只有修改前端源码后才需要重新构建，要求 Node.js `^20.19.0` 或 `>=22.12.0`。

```powershell
.\scripts\build_frontend.ps1
```

脚本会执行 `npm install`、`npm run build`，并把结果输出到 `frontend\dist\`。也可以手动执行：

```powershell
cd frontend
npm install
npm run build
```

开发时可同时运行后端和 Vite：

```powershell
# 终端 1：后端（8080）
.\x64\Debug\Community_Visitor.exe --no-open

# 终端 2：Vite（5173，/api 代理到 8080）
cd frontend
npm install; npm run dev
```

访问 `http://127.0.0.1:5173`。交付运行时仍然用 `frontend/dist` 和 8080 端口。

## 六、接口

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

## 七、注意

- 调试时是 console 程序，浏览器会自动打开；服务进程需要保持运行。
- 登录 token 存在内存中，重启后端后需要重新登录。
- 登录后的首页只有“暂无内容”的空状态，这是当前版本的设计。
- `.gitignore` 已忽略数据库文件、`frontend/node_modules/`、VS 构建缓存；但 **`frontend/dist/` 需要提交**，这样不安装 Node 也能直接 F5 运行。
- 旧的 `sqlite_demo.db` 已移到 `database\legacy\`，不要和当前用户数据库混淆。

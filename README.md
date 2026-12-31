# Community_Visitor（成员一阶段：账号与权限）

这是社区访客登记管理系统的分阶段重构工程。**当前只完成成员一职责**，后续成员会在这个骨架上继续加入居民、来访、异常事件、导出和二维码功能。

## 当前已实现

- 登录、注册、验证码、Token 会话
- 管理员 / 门岗两种角色
- 管理员用户管理：新增、查看、修改、删除门岗账号；系统只保留默认管理员 `admin`
- 门岗不能访问用户管理
- 顶栏显示当前账号、角色，支持切换账户和退出登录
- 首页显示当前账号和角色
- 修改密码
- 控制台菜单：登录、用户管理、修改密码
- SQLite 数据库结构只包含 `users` 表

## 当前不包含

以下功能属于后续成员阶段，当前工程没有加入对应接口、页面和菜单：

- 居民管理
- 访客申请审核
- 访客签入、当前在访、历史记录
- 异常事件登记
- 统计报表、导出记录
- 二维码、二维码投屏页

## 直接运行

1. 打开 `Community_Visitor.sln`
2. 选择 **Debug | x64**
3. 按 **F5**
4. 浏览器打开：

```text
http://127.0.0.1:8080/
```

默认账号：

| 角色 | 用户名 | 密码 |
|---|---|---|
| 管理员 | `admin` | `admin123` |
| 门岗 | `guard` | `guard123` |

不自动打开浏览器：

```powershell
cd E:\Community_Visitor\Community_Visitor
.\x64\Debug\Community_Visitor.exe --no-open
```

控制台模式：

```powershell
.\x64\Debug\Community_Visitor.exe --console
```

## 目录结构

```text
Community_Visitor/
├─ backend/
│  ├─ cpp/                           # C++ 源文件
│  │  ├─ Main.cpp
│  │  ├─ app/App.cpp
│  │  ├─ core/
│  │  │  ├─ Database.cpp
│  │  │  ├─ SqliteApi.cpp
│  │  │  ├─ Schema.cpp
│  │  │  ├─ Bootstrap.cpp
│  │  │  ├─ PasswordHasher.cpp
│  │  │  ├─ TimeUtil.cpp
│  │  │  └─ UserService.cpp
│  │  ├─ util/
│  │  │  ├─ Console.cpp
│  │  │  └─ PathUtil.cpp
│  │  └─ web/
│  │     ├─ ApiSupport.cpp
│  │     ├─ CaptchaStore.cpp
│  │     ├─ JsonUtil.cpp
│  │     ├─ SessionStore.cpp
│  │     ├─ WebServer.cpp
│  │     └─ modules/account/AccountModule.cpp
│  └─ headers/                       # C++ 头文件
│     ├─ app/App.h
│     ├─ core/
│     │  ├─ Database.h
│     │  ├─ SqliteApi.h
│     │  ├─ Schema.h
│     │  ├─ Bootstrap.h
│     │  ├─ Models.h
│     │  ├─ PasswordHasher.h
│     │  ├─ TimeUtil.h
│     │  └─ UserService.h
│     ├─ util/
│     │  ├─ Console.h
│     │  ├─ Optional.h
│     │  └─ PathUtil.h
│     ├─ web/
│     │  ├─ ApiSupport.h
│     │  ├─ CaptchaStore.h
│     │  ├─ JsonUtil.h
│     │  ├─ SessionStore.h
│     │  ├─ WebContext.h
│     │  ├─ WebServer.h
│     │  └─ modules/account/AccountModule.h
│     └─ third_party/
│        ├─ httplib.h
│        └─ nlohmann/json.hpp
├─ frontend/
│  ├─ src/modules/account/          # 登录、注册、用户管理、修改密码
│  ├─ src/modules/platform/HomeView.vue
│  ├─ src/layout/AdminLayout.vue
│  ├─ src/router.js
│  ├─ src/api.js
│  ├─ dist/                         # 当前成员一阶段构建产物
│  ├─ package.json
│  ├─ vite.config.js
│  └─ index.html
├─ data/                            # 运行时数据库，首次启动创建 visitor.db
├─ Community_Visitor.sln
├─ Community_Visitor.vcxproj
└─ README.md
```

`backend/cpp` 存放 C++ 源文件，`backend/headers` 存放 C++ 头文件；`Community_Visitor.vcxproj` 已按成员一阶段只包含 17 个 `.cpp` 和 19 个项目头文件。工程包含目录为：

```text
$(ProjectDir)backend\headers
```

## 数据库

本阶段数据库为：

```text
data\visitor.db
```

当前只有 `users` 表，首次启动会自动创建：

```sql
SELECT id, username, role, created_at FROM users ORDER BY id;
```

旧骨架目录 `database/` 和 `database\community_visitor.db` 不再用于这一版程序。

## 重新构建前端

```powershell
cd E:\Community_Visitor\Community_Visitor\frontend
npm install
npm run build
```

重新构建后，`frontend/dist` 仍是成员一阶段的页面。后端启动时会重新托管该目录。

## 后续阶段

后续成员将在此基础上逐步增加：

- 成员二：居民、签入、在访、历史
- 成员三：异常事件、统计、导出
- 成员四：二维码、投屏、申请审核
- 成员五：测试与验收

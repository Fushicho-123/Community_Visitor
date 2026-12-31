# 阶段 04：成员四（二维码与申请审核）

## 相对阶段 03 新增

- 二维码投屏页 `kiosk.html`
- 访客二维码、二维码会话交换
- 管理员/门岗顶栏和首页快捷入口打开二维码投屏
- 公开访客申请填写页
- 管理员审核访客申请：通过、拒绝
- 公开居民列表、公开访客档案
- 网络地址接口，手机可与电脑在同一局域网访问
- 兼容旧数据结构迁移
- 数据库增加 `visitor_requests` 表，并补全二维码相关接口

## 本阶段完成最终版全部业务功能。

## 使用方法

1. 选择要使用的阶段文件夹。
2. 把阶段文件夹里的全部内容复制到 `Community_Visitor` 工程根目录，选择“覆盖”即可。
3. 本阶段需要的 `backend/cpp/Main.cpp`、`Community_Visitor.vcxproj`、`.vcxproj.filters`、`Community_Visitor.sln` 都已包含在文件夹中；不需要手动修改 `WebServer.cpp`、`WebContext.h`、`Schema.cpp`、`Bootstrap.cpp`、`Models.h`、`JsonUtil.cpp`、`App.cpp`，也不需要手动往 Visual Studio 工程里添加源码。
4. 打开 `Community_Visitor.sln`，选择 **Debug | x64**，按 F5 运行。

> 每个阶段都是“截至目前为止的完整快照”，不是只含新增文件的补丁。按 01 → 02 → 03 → 04 → 05 顺序覆盖即可。

## 运行

```powershell
cd Community_Visitor
.\x64\Debug\Community_Visitor.exe --no-open
```

默认账号：

| 角色 | 用户名 | 密码 |
|---|---|---|
| 管理员 | `admin` | `admin123` |
| 门岗 | `guard` | `guard123` |

控制台模式：

```powershell
.\x64\Debug\Community_Visitor.exe --console
```

## 前端

`frontend/dist` 已经是当前阶段的构建产物，直接复制即可运行。若修改了 `frontend/src`，执行：

```powershell
cd frontend
npm install
npm run build
```

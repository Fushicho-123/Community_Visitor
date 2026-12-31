# 阶段 03：成员三（异常事件、统计、导出）

## 相对阶段 02 新增

- 异常事件登记：管理员和门岗都可以登记和修改处理结果
- 统计报表：当前在访、今日签入/签离、累计来访、异常事件数、热门楼栋/事由
- 导出记录：导出 XLSX（`访客表` + `异常事件表`），保留 CSV 兼容导出
- 首页概览显示统计和异常事件相关入口
- 控制台增加异常事件、统计报表、导出菜单
- 数据库增加 `abnormal_events` 表

## 本阶段仍不包含

二维码、二维码投屏、访客申请审核、公开访客登记。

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

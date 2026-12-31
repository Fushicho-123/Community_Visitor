# 阶段 02：成员二（居民与来访）

## 相对阶段 01 新增

- 居民管理：新增、查看、修改、删除
- 电脑端访客签入、签离
- 当前在访
- 历史记录查询
- 门岗只能查看本人登记的来访记录
- 访客档案按“姓名 + 手机号”复用
- 数据库增加 `residents`、`visitors`、`visit_records` 表，首次运行补入 3 条示例居民
- 控制台增加居民、签入/签离、在访、历史记录菜单

## 本阶段仍不包含

异常事件、统计报表、导出、二维码、二维码投屏、访客申请审核。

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

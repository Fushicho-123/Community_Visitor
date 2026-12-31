# 阶段 05：成员五（测试与验收）

## 相对阶段 04 新增

- 原生 CppUnitTest 测试工程 `Community_Visitor_tests`
- 18 项原生测试：账号、权限、密码、居民、访客档案、签入/签离、在访、历史、异常事件、导出工作簿、申请审核
- Web API 冒烟脚本：`tests/web_api_smoke.ps1`
- 控制台冒烟脚本：`tests/smoke_test.ps1`
- 解决方案 `Community_Visitor.sln` 同时包含应用和测试工程
- 其余应用功能与阶段 04 相同

## 测试

在 Visual Studio 的 Test Explorer 运行 `Community_Visitor_tests`，或在项目根目录执行：

```powershell
$vstest = "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\Extensions\TestPlatform\vstest.console.exe"
& $vstest ".\build\vs\x64\Debug\Community_Visitor_tests.dll" /Platform:x64
```

应用冒烟：

```powershell
powershell -ExecutionPolicy Bypass -File .\tests\smoke_test.ps1
powershell -ExecutionPolicy Bypass -File .\tests\web_api_smoke.ps1
```

Main.cpp 已包含在 `backend/cpp/Main.cpp`，本阶段不改入口代码，只增加测试相关文件。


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

# 测试说明（最终版）

当前项目默认启动 Web 服务；控制台模式需要显式加上 `--console`。

## 1. Visual Studio 原生单元测试

打开 Visual Studio 解决方案，Build Solution 后在 Test Explorer 中运行 `Community_Visitor_tests`。测试工程使用 VS 自带 `CppUnitTestFramework`，最终包含 **18 项**：

- `PasswordHasherTests`（2）：同盐同密码哈希一致、正确/错误密码校验。
- `UserServiceTests`（4）：登录成功/失败、禁止第二个管理员、修改门岗、删除门岗并保护默认管理员。
- `ResidentServiceTests`（3）：居民修改、重复房间拒绝、删除居民与房间复用。
- `VisitServiceTests`（4）：签入签离与车牌、重复在访拒绝、门岗归属范围、姓名+手机号复用并更新单位/车牌。
- `VisitorRequestServiceTests`（2）：手机申请提交/重复待审核/审核通过/拒绝、手动修改单位和车牌后更新访客信息。
- `AbnormalEventServiceTests`（2）：异常事件新增/列表/处理结果、空类型或空描述拒绝。
- `ExportWorkbookTests`（1）：一键导出 XLSX 含“访客表”“异常事件表”及对应数据。

命令行执行：

```powershell
$vstest = "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\TestWindow\vstest.console.exe"
& $vstest ".\build\vs\x64\Debug\Community_Visitor_tests.dll" /logger:console
```

最终结果：18 项全部通过。测试已移除黑名单、证件号相关用例，新增访客信息表字段检查、异常事件检查、两表 Excel 导出检查。

## 2. 控制台自动化冒烟测试

先执行 `msbuild Community_Visitor.sln /p:Configuration=Debug /p:Platform=x64` 生成 `x64\Debug\Community_Visitor.exe`，再在项目根目录执行：

```powershell
.\tests\smoke_test.ps1
```

它使用 `smoke_input.txt` 和 `--console` 驱动控制台版，覆盖：

- 首次初始化、管理员/门岗登录；
- 管理员新增居民、新增门岗；
- 异常事件登记和查看；
- 门岗带车牌签入、自动填充、当前在访、签离、历史查询；
- 管理员统计报表；
- 兼容 CSV 导出（无证件号、有车牌号）；并断言控制台不再出现黑名单文字。

测试脚本会生成 `tests/smoke.db`、`tests/smoke_output.txt` 和 `tests/visits_export.csv`。

## 3. Web API 自动化冒烟测试

要求：

- 已通过 Visual Studio 生成 `x64\Debug\Community_Visitor.exe`，或已执行 `msbuild Community_Visitor.sln /p:Configuration=Debug /p:Platform=x64`；
- 已生成 `frontend/dist`（含 `index.html` 和 `kiosk.html`）；
- 当前机器有 `curl.exe`（Windows 10/11 自带）。

执行：

```powershell
.\tests\web_api_smoke.ps1
```

脚本会在 `tests\web_api_smoke.db` 上启动临时 Web 服务（端口 18080，不自动打开浏览器），覆盖：

- 健康检查、`/kiosk.html` 公开访问；
- 公开网络地址和公开二维码令牌、二维码换表单会话；
- 管理员/门岗登录、当前用户、公开注册门岗；
- 公开居民选项无 `name/phone`，有 `building/unit/room`；
- 居民新增/修改/删除、门岗禁止居民写操作；
- 带车牌签入、重复在访拒绝、签离；
- 登录后的姓名+手机号访客信息查询；
- 同一姓名+手机号二次签入 `visitorReused=true`，单位/车牌更新；
- 管理员全部记录与门岗本人记录范围，门岗越权签离 403；
- 手机端表单令牌校验、访客信息自动填充、申请提交、重复待审核拒绝、审核通过/拒绝；
- 异常事件管理员/门岗新增、列表、处理结果更新、未登录 401；
- 统计报表 `abnormalEventCount`、门岗报表 403；
- `/api/blacklist` 已返回 404；
- 兼容 CSV 导出带 BOM、含车牌号、不含证件号。
- 一键导出 `visits_export.xlsx` 为 ZIP/XLSX，含“访客表”“异常事件表”，异常事件表有真实事件数据。

最终输出：

```text
WEB_API_SMOKE_PASS: final visitor features, name+phone autofill, cascade resident data, abnormal events, two-sheet export, no blacklist, auth/role checks passed.
```

端口被占用时可以指定：

```powershell
.\tests\web_api_smoke.ps1 -Port 18081
```

## 4. 补充验证输入

控制台的补充输入仍可用于旧业务场景，每次请使用新数据库：

```powershell
cmd /d /c "x64\Debug\Community_Visitor.exe --console --db tests\duplicate_active.db < tests\duplicate_active_input.txt"
cmd /d /c "x64\Debug\Community_Visitor.exe --console --db tests\password_change.db < tests\password_change_input.txt"
```

- `duplicate_active_input.txt`：同一姓名+手机号尚未签离时再次签入，应看到“该访客还有未签离的来访记录”。
- `password_change_input.txt`：门岗修改密码后退出，用新密码重新登录。

测试数据库、输出文件、CSV 均可删除。

## 5. Web 页面人工复验

启动 Web 服务后：

- 启动时先出现登录/注册页；管理员和门岗登录后，点击顶栏或首页快捷操作第一项都能打开二维码投屏页；投屏页本身不需要登录。
- 投屏页不需要登录；大二维码每 10 秒刷新；只监听 `127.0.0.1` 时有警告。
- 管理员 `admin / admin123`、门岗 `guard / guard123` 登录，验证码可刷新。
- 注册新账号后获得门岗权限。
- 左侧菜单随角色变化；管理员和门岗都有“异常事件登记”，都没有“黑名单管理”。
- 居民管理新增/编辑/删除；删除居民后从选择数据中消失，房间可复用。
- 电脑签入页：被访居民是楼栋→单元→房间号三级下拉，不显示姓名；输入姓名+手机号自动填充单位/车牌；有车牌输入框；没有身份证输入框。
- 门岗只能看到本人登记的当前在访和历史；管理员看全部；门岗不能签离他人记录。
- 同一姓名+手机号签离后再次签入，提示复用已有访客信息，单位/车牌按最新输入更新；历史记录访客档案 ID 相同。
- 手机扫码页不需要登录；没有身份证输入框；有车牌输入框；居民三级联动且隐藏姓名；输入姓名+手机号自动填充；二维码过期/重复待审核有提示。
- 管理员和门岗分别审核手机申请：通过生成记录，拒绝保存原因；无黑名单标记。
- 异常事件新增、列表、补写处理结果；管理员和门岗都可操作。
- 侧边栏业务菜单顺序为首页→访客申请审核→异常事件登记→当前在访→历史记录→访客二维码→访客签入；统计报表显示“异常事件登记数量”而不是“黑名单人数”；首页快捷操作第一项为“二维码投屏”。
- 管理员在“导出记录”点击“一键导出”，下载 `visits_export.xlsx`，含“访客表”和“异常事件表”，无证件号且有车牌号。
- 修改密码、退出/切换账户。

页面视觉和按钮交互可由项目负责人最终人工复验；接口层由 `web_api_smoke.ps1` 覆盖。

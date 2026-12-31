$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$exe = Join-Path $root "x64\Debug\Community_Visitor.exe"
if (-not (Test-Path -LiteralPath $exe)) {
    throw "未找到 $exe，请先编译 Community_Visitor.sln 的 Debug|x64"
}

$testDir = Join-Path $root "tests"
$db = Join-Path $testDir "smoke.db"
$inputPath = Join-Path $testDir "smoke_input.txt"
$outputPath = Join-Path $testDir "smoke_output.txt"
$errorPath = Join-Path $testDir "smoke_error.txt"
$exportPath = Join-Path $testDir "visits_export.csv"

foreach ($suffix in @("", "-wal", "-shm")) {
    $path = $db + $suffix
    if (Test-Path -LiteralPath $path) {
        Remove-Item -LiteralPath $path -Force
    }
}

$command = "`"$exe`" --console --db `"$db`" < `"$inputPath`" > `"$outputPath`" 2> `"$errorPath`""
& cmd.exe /d /c $command
if ($LASTEXITCODE -ne 0) {
    Get-Content -LiteralPath $errorPath -Encoding UTF8 -ErrorAction SilentlyContinue
    throw "冒烟测试进程退出码为 $LASTEXITCODE"
}

$text = Get-Content -LiteralPath $outputPath -Raw -Encoding UTF8
$checks = @(
    "首次运行已创建演示账号",
    "居民档案创建成功",
    "门岗账号创建成功",
    "异常事件登记成功",
    "签入成功",
    "湘A12345",
    "签离成功",
    "统计报表",
    "异常事件数",
    "导出访客记录"
)
foreach ($check in $checks) {
    if ($text -notlike "*$check*") {
        throw "输出缺少断言：$check"
    }
}
if ($text -like "*黑名单*") {
    throw "最终版控制台仍出现黑名单相关文字"
}
if (-not (Test-Path -LiteralPath $exportPath)) {
    throw "未找到导出文件：$exportPath"
}
$exportText = [System.IO.File]::ReadAllText($exportPath, [System.Text.Encoding]::UTF8)
if ($exportText -match "证件号") {
    throw "导出文件仍然包含证件号列"
}
if ($exportText -notmatch "车牌号") {
    throw "导出文件缺少车牌号列"
}

Write-Host "SMOKE_TEST_PASS: 居民/门岗管理、异常事件登记、姓名+手机号签入与自动填充、车牌、签离、统计和无证件号 CSV 导出均通过。"

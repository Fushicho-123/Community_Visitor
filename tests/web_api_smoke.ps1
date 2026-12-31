param(
    [int]$Port = 18080
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$exe = Join-Path $root "x64\Debug\Community_Visitor.exe"
if (-not (Test-Path -LiteralPath $exe)) {
    $exe = Join-Path $root "x64\Release\Community_Visitor.exe"
}
if (-not (Test-Path -LiteralPath $exe)) {
    throw "Community_Visitor.exe was not found. Build Community_Visitor.sln (Debug|x64) first."
}
if (-not (Get-Command curl.exe -ErrorAction SilentlyContinue)) {
    throw "curl.exe was not found. Windows 10/11 normally provides it."
}

$testDir = Join-Path $root "tests"
$db = Join-Path $testDir "web_api_smoke.db"
$relativeDb = "tests\web_api_smoke.db"
$base = "http://127.0.0.1:$Port"
$serverOut = Join-Path $testDir "web_smoke_server.out.txt"
$serverErr = Join-Path $testDir "web_smoke_server.err.txt"
$exportPath = Join-Path $testDir "visits_export.csv"
$xlsxPath = Join-Path $testDir "visits_export.xlsx"
$xlsxZip = Join-Path $testDir "visits_export_xlsx.zip"
$xlsxExtract = Join-Path $testDir "visits_export_xlsx"

foreach ($suffix in @("", "-wal", "-shm")) {
    $path = $db + $suffix
    if (Test-Path -LiteralPath $path) {
        Remove-Item -LiteralPath $path -Force
    }
}
foreach ($path in @($serverOut, $serverErr, $exportPath, $xlsxPath, $xlsxZip)) {
    if (Test-Path -LiteralPath $path) {
        Remove-Item -LiteralPath $path -Force
    }
}
if (Test-Path -LiteralPath $xlsxExtract) {
    Remove-Item -LiteralPath $xlsxExtract -Recurse -Force
}

function Invoke-CvsApi {
    param(
        [string]$Method,
        [string]$Path,
        [string]$Token,
        $Body
    )

    $arguments = @("-s", "-S", "-X", $Method, "-H", "Content-Type: application/json; charset=utf-8")
    if ($Token) {
        $arguments += @("-H", "Authorization: Bearer $Token")
    }

    $bodyFile = $null
    if ($null -ne $Body) {
        $bodyFile = [System.IO.Path]::GetTempFileName()
        $json = $Body | ConvertTo-Json -Depth 10 -Compress
        $utf8 = New-Object System.Text.UTF8Encoding($false)
        [System.IO.File]::WriteAllText($bodyFile, $json, $utf8)
        $arguments += @("--data-binary", "@$bodyFile")
    }

    $arguments += @("-w", "`n%{http_code}", ($base + $Path))

    try {
        $output = @(& curl.exe @arguments)
        if ($LASTEXITCODE -ne 0) {
            throw "curl failed for $Method $Path"
        }
        $status = [int]$output[-1]
        $content = ""
        if ($output.Count -gt 1) {
            $content = ($output[0..($output.Count - 2)] -join "`n")
        }
        $jsonObject = $null
        if (-not [string]::IsNullOrWhiteSpace($content)) {
            $jsonObject = $content | ConvertFrom-Json
        }
        return [pscustomobject]@{
            Status = $status
            Content = $content
            Json = $jsonObject
        }
    }
    finally {
        if ($bodyFile -and (Test-Path -LiteralPath $bodyFile)) {
            Remove-Item -LiteralPath $bodyFile -Force
        }
    }
}

function Assert-True {
    param([bool]$Condition, [string]$Message)
    if (-not $Condition) {
        throw "ASSERT FAILED: $Message"
    }
}

function Assert-Status {
    param($Response, [int]$Expected, [string]$Label)
    if ($Response.Status -ne $Expected) {
        throw "ASSERT FAILED: $Label expected HTTP $Expected but got $($Response.Status). Body: $($Response.Content)"
    }
}

function Get-Captcha {
    $response = Invoke-CvsApi "GET" "/api/captcha" $null $null
    Assert-Status $response 200 "captcha"
    $svg = $response.Json.data.svg
    $textMatches = [regex]::Matches($svg, '<text[^>]*>([^<])</text>')
    $code = -join @($textMatches | ForEach-Object { $_.Groups[1].Value })
    Assert-True ($code.Length -eq 4) "captcha has 4 characters"
    return [pscustomobject]@{
        Id = $response.Json.data.captchaId
        Code = $code
        Svg = $svg
    }
}

function Invoke-CaptchaLogin {
    param([string]$Username, [string]$Password)
    $captcha = Get-Captcha
    return Invoke-CvsApi "POST" "/api/login" $null @{
        username = $Username
        password = $Password
        captchaId = $captcha.Id
        captchaCode = $captcha.Code
    }
}

function Get-PublicQrFormToken {
    $tokenResponse = Invoke-CvsApi "GET" "/api/public/visitor-qr-token" $null $null
    Assert-Status $tokenResponse 200 "public qr token"
    $session = Invoke-CvsApi "POST" "/api/public/qr-sessions" $null @{
        qrToken = $tokenResponse.Json.data.token
    }
    Assert-Status $session 200 "public qr exchange"
    return $session.Json.data.formToken
}

function Submit-PublicVisitor {
    param(
        [string]$Name,
        [string]$Phone,
        [string]$LicensePlate,
        [int]$ResidentId,
        [string]$FormToken
    )
    $captcha = Get-Captcha
    return Invoke-CvsApi "POST" "/api/public/visitor-requests" $null @{
        formToken = $FormToken
        name = $Name
        phone = $Phone
        company = "手机测试单位"
        licensePlate = $LicensePlate
        purpose = "手机端访客申请"
        residentId = $ResidentId
        captchaId = $captcha.Id
        captchaCode = $captcha.Code
    }
}

$serverProcess = $null
try {
    $arguments = @("--db", $relativeDb, "--no-open", "--port", "$Port")
    $serverProcess = Start-Process -FilePath $exe -ArgumentList $arguments `
        -WorkingDirectory $root -PassThru -WindowStyle Hidden `
        -RedirectStandardOutput $serverOut -RedirectStandardError $serverErr

    $ready = $false
    for ($i = 0; $i -lt 40; $i++) {
        Start-Sleep -Milliseconds 250
        try {
            $health = Invoke-WebRequest -UseBasicParsing -Uri "$base/api/health" -TimeoutSec 2
            if ($health.StatusCode -eq 200) {
                $ready = $true
                break
            }
        } catch {
        }
    }
    if (-not $ready) {
        $errText = ""
        if (Test-Path -LiteralPath $serverErr) {
            $errText = Get-Content -LiteralPath $serverErr -Raw -ErrorAction SilentlyContinue
        }
        throw "Web service did not become ready. $errText"
    }

    $health = Invoke-CvsApi "GET" "/api/health" $null $null
    Assert-Status $health 200 "health"

    $kiosk = Invoke-WebRequest -UseBasicParsing -Uri "$base/kiosk.html" -TimeoutSec 5
    Assert-True ($kiosk.StatusCode -eq 200) "kiosk page is public"
    Assert-True ($kiosk.Content -match 'id="kiosk"') "kiosk page has visitor root"

    $network = Invoke-CvsApi "GET" "/api/public/network-info" $null $null
    Assert-Status $network 200 "public network info"
    Assert-True (@($network.Json.data.addresses).Count -ge 1) "public network addresses"

    $adminLogin = Invoke-CaptchaLogin "admin" "admin123"
    Assert-Status $adminLogin 200 "admin login"
    $adminToken = $adminLogin.Json.data.token

    $guardLogin = Invoke-CaptchaLogin "guard" "guard123"
    Assert-Status $guardLogin 200 "guard login"
    $guardToken = $guardLogin.Json.data.token

    $adminMe = Invoke-CvsApi "GET" "/api/me" $adminToken $null
    Assert-Status $adminMe 200 "admin me"
    Assert-True ($adminMe.Json.data.role -eq "admin") "admin role"
    $guardMe = Invoke-CvsApi "GET" "/api/me" $guardToken $null
    Assert-Status $guardMe 200 "guard me"
    Assert-True ($guardMe.Json.data.role -eq "guard") "guard role"

    $registerCaptcha = Get-Captcha
    $register = Invoke-CvsApi "POST" "/api/register" $null @{
        username = "api_guard"
        password = "api_guard123"
        confirmPassword = "api_guard123"
        captchaId = $registerCaptcha.Id
        captchaCode = $registerCaptcha.Code
    }
    Assert-Status $register 200 "guard registration"
    $apiGuardLogin = Invoke-CaptchaLogin "api_guard" "api_guard123"
    Assert-Status $apiGuardLogin 200 "new guard login"

    $publicResidents = Invoke-CvsApi "GET" "/api/public/residents" $null $null
    Assert-Status $publicResidents 200 "public resident options"
    $publicList = @($publicResidents.Json.data)
    Assert-True ($publicList.Count -ge 1) "public resident options not empty"
    Assert-True (-not (@($publicList[0].PSObject.Properties.Name) -contains "name")) "public resident options hide name"
    Assert-True (-not (@($publicList[0].PSObject.Properties.Name) -contains "phone")) "public resident options hide phone"
    Assert-True (@($publicList[0].PSObject.Properties.Name) -contains "building") "public resident has building"
    $residentId = [int]$publicList[0].id

    $newResident = Invoke-CvsApi "POST" "/api/residents" $adminToken @{
        name = "API 测试居民"
        building = "88号楼"
        unit = "2单元"
        room = "802"
        phone = "13900008888"
    }
    Assert-Status $newResident 200 "resident create"
    $newResidentId = [int]$newResident.Json.data.id
    $updateResident = Invoke-CvsApi "POST" "/api/residents/update" $adminToken @{
        id = $newResidentId
        name = "API 测试居民修改"
        building = "88号楼"
        unit = "2单元"
        room = "803"
        phone = "13900008889"
    }
    Assert-Status $updateResident 200 "resident update"
    $updateResident = Invoke-CvsApi "POST" "/api/residents/update" $adminToken @{
        id = $newResidentId
        name = "API 测试居民修改"
        building = "88号楼"
        unit = "2单元"
        room = "803"
        phone = "13900008889"
    }
    Assert-Status $updateResident 200 "resident update again"
    $deleteResident = Invoke-CvsApi "POST" "/api/residents/delete" $adminToken @{
        id = $newResidentId
    }
    Assert-Status $deleteResident 200 "resident delete"

    $guardUsers = Invoke-CvsApi "GET" "/api/users" $guardToken $null
    Assert-Status $guardUsers 403 "guard cannot list users"
    $guardResidentWrite = Invoke-CvsApi "POST" "/api/residents" $guardToken @{
        name = "forbidden"
        building = "1"
        unit = "1"
        room = "999"
        phone = "1"
    }
    Assert-Status $guardResidentWrite 403 "guard cannot create resident"

    $checkin = Invoke-CvsApi "POST" "/api/visits/checkin" $adminToken @{
        visitorName = "API访客"
        phone = "13911112222"
        company = "旧单位"
        licensePlate = "湘A12345"
        purpose = "单元测试"
        residentId = $residentId
    }
    Assert-Status $checkin 200 "visit check-in with license plate"
    $recordId = [int]$checkin.Json.data.recordId
    Assert-True ($checkin.Json.data.visitorReused -eq $false) "first check-in not reused"
    $duplicateActive = Invoke-CvsApi "POST" "/api/visits/checkin" $adminToken @{
        visitorName = "API访客"
        phone = "13911112222"
        company = "旧单位"
        licensePlate = "湘A12345"
        purpose = "重复测试"
        residentId = $residentId
    }
    Assert-Status $duplicateActive 400 "duplicate active visit rejected"
    $lookup = Invoke-CvsApi "GET" "/api/visitor-profile?name=API%E8%AE%BF%E5%AE%A2&phone=13911112222" $guardToken $null
    Assert-Status $lookup 200 "authenticated visitor profile lookup"
    Assert-True ($lookup.Json.data.found -eq $true) "profile lookup found"
    Assert-True ($lookup.Json.data.company -eq "旧单位") "profile lookup company"
    Assert-True ($lookup.Json.data.licensePlate -eq "湘A12345") "profile lookup plate"
    $checkout = Invoke-CvsApi "POST" "/api/visits/checkout" $adminToken @{ recordId = $recordId }
    Assert-Status $checkout 200 "visit checkout"

    $secondCheckin = Invoke-CvsApi "POST" "/api/visits/checkin" $guardToken @{
        visitorName = "API访客"
        phone = "13911112222"
        company = "新单位"
        licensePlate = "湘B54321"
        purpose = "第二次来访"
        residentId = $residentId
    }
    Assert-Status $secondCheckin 200 "second visit by same name+phone"
    Assert-True ($secondCheckin.Json.data.visitorReused -eq $true) "name+phone profile reused"
    $secondLookup = Invoke-CvsApi "GET" "/api/visitor-profile?name=API%E8%AE%BF%E5%AE%A2&phone=13911112222" $adminToken $null
    Assert-Status $secondLookup 200 "updated visitor profile lookup"
    Assert-True ($secondLookup.Json.data.company -eq "新单位") "profile company updated"
    Assert-True ($secondLookup.Json.data.licensePlate -eq "湘B54321") "profile plate updated"
    $secondCheckout = Invoke-CvsApi "POST" "/api/visits/checkout" $guardToken @{ recordId = [int]$secondCheckin.Json.data.recordId }
    Assert-Status $secondCheckout 200 "second visit checkout"

    $scopeCheckin = Invoke-CvsApi "POST" "/api/visits/checkin" $adminToken @{
        visitorName = "管理员范围访客"
        phone = "13911113333"
        company = "范围测试"
        licensePlate = ""
        purpose = "范围测试"
        residentId = $residentId
    }
    Assert-Status $scopeCheckin 200 "admin-owned visit"
    $scopeRecordId = [int]$scopeCheckin.Json.data.recordId
    $guardActive = Invoke-CvsApi "GET" "/api/visits/active" $guardToken $null
    Assert-Status $guardActive 200 "guard active"
    Assert-True (@($guardActive.Json.data | Where-Object { $_.recordId -eq $scopeRecordId }).Count -eq 0) "guard cannot see admin-owned record"
    $guardForbiddenCheckout = Invoke-CvsApi "POST" "/api/visits/checkout" $guardToken @{ recordId = $scopeRecordId }
    Assert-Status $guardForbiddenCheckout 403 "guard cannot checkout admin-owned record"
    $scopeCheckout = Invoke-CvsApi "POST" "/api/visits/checkout" $adminToken @{ recordId = $scopeRecordId }
    Assert-Status $scopeCheckout 200 "admin checkout own record"

    $formToken = Get-PublicQrFormToken
    $publicProfile = Invoke-CvsApi "POST" "/api/public/visitor-profile" $null @{
        formToken = $formToken
        name = "API访客"
        phone = "13911112222"
    }
    Assert-Status $publicProfile 200 "public visitor profile autofill"
    Assert-True ($publicProfile.Json.data.found -eq $true) "public autofill finds visitor"
    Assert-True ($publicProfile.Json.data.company -eq "新单位") "public autofill company"
    $badProfile = Invoke-CvsApi "POST" "/api/public/visitor-profile" $null @{
        formToken = "invalid"
        name = "API访客"
        phone = "13911112222"
    }
    Assert-Status $badProfile 400 "public profile requires form token"

    $mobile = Submit-PublicVisitor "手机访客" "13922223333" "湘C11111" $residentId $formToken
    Assert-Status $mobile 200 "mobile request submitted"
    $mobileId = [int]$mobile.Json.data.requestId
    $mobileDuplicate = Submit-PublicVisitor "手机访客" "13922223333" "湘C11111" $residentId $formToken
    Assert-Status $mobileDuplicate 400 "duplicate pending request rejected"
    $pending = Invoke-CvsApi "GET" "/api/visitor-requests?status=PENDING" $guardToken $null
    Assert-Status $pending 200 "guard pending requests"
    Assert-True (@($pending.Json.data | Where-Object { $_.id -eq $mobileId }).Count -eq 1) "guard sees pending mobile request"
    $mobileApprove = Invoke-CvsApi "POST" "/api/visitor-requests/approve" $guardToken @{ id = $mobileId }
    Assert-Status $mobileApprove 200 "guard approves mobile request"
    $mobileRecordId = [int]$mobileApprove.Json.data.recordId
    $guardMobileActive = Invoke-CvsApi "GET" "/api/visits/active" $guardToken $null
    Assert-Status $guardMobileActive 200 "guard active after mobile approval"
    Assert-True (@($guardMobileActive.Json.data | Where-Object { $_.recordId -eq $mobileRecordId }).Count -eq 1) "guard owns mobile-approved record"
    $mobileCheckout = Invoke-CvsApi "POST" "/api/visits/checkout" $guardToken @{ recordId = $mobileRecordId }
    Assert-Status $mobileCheckout 200 "guard checkout mobile record"

    $mobileReject = Submit-PublicVisitor "手机拒绝访客" "13933334444" "" $residentId $formToken
    Assert-Status $mobileReject 200 "mobile request for rejection"
    $mobileRejectId = [int]$mobileReject.Json.data.requestId
    $reject = Invoke-CvsApi "POST" "/api/visitor-requests/reject" $guardToken @{
        id = $mobileRejectId
        reason = "信息不完整"
    }
    Assert-Status $reject 200 "guard rejects mobile request"
    $rejected = Invoke-CvsApi "GET" "/api/visitor-requests?status=REJECTED" $adminToken $null
    Assert-Status $rejected 200 "rejected requests"
    Assert-True (@($rejected.Json.data | Where-Object { $_.id -eq $mobileRejectId -and $_.rejectReason -eq "信息不完整" }).Count -eq 1) "reject reason saved"

    $anonymousProfile = Invoke-CvsApi "GET" "/api/visitor-profile?name=API%E8%AE%BF%E5%AE%A2&phone=13911112222" $null $null
    Assert-Status $anonymousProfile 401 "anonymous profile lookup rejected"

    $eventByGuard = Invoke-CvsApi "POST" "/api/abnormal-events" $guardToken @{
        eventTime = "2026-12-30 10:00:00"
        location = "东门"
        eventType = "访客纠纷"
        description = "访客发生口角"
        handlingResult = "现场协调"
    }
    Assert-Status $eventByGuard 200 "guard abnormal event registration"
    $eventId = [int]$eventByGuard.Json.data.id
    $eventByAdmin = Invoke-CvsApi "POST" "/api/abnormal-events" $adminToken @{
        eventTime = "2026-12-30 11:00:00"
        location = "南门"
        eventType = "设备故障"
        description = "门禁设备异常"
        handlingResult = ""
    }
    Assert-Status $eventByAdmin 200 "admin abnormal event registration"
    $eventList = Invoke-CvsApi "GET" "/api/abnormal-events" $guardToken $null
    Assert-Status $eventList 200 "guard abnormal event list"
    Assert-True (@($eventList.Json.data).Count -ge 2) "abnormal event list contains events"
    $eventUpdate = Invoke-CvsApi "POST" "/api/abnormal-events/update" $guardToken @{
        id = $eventId
        eventTime = "2026-12-30 10:00:00"
        location = "东门"
        eventType = "访客纠纷"
        description = "访客发生口角"
        handlingResult = "已完成处理"
    }
    Assert-Status $eventUpdate 200 "guard updates handling result"
    $eventListAfter = Invoke-CvsApi "GET" "/api/abnormal-events" $adminToken $null
    Assert-Status $eventListAfter 200 "admin abnormal event list"
    $updated = @($eventListAfter.Json.data | Where-Object { $_.id -eq $eventId })
    Assert-True ($updated.Count -eq 1 -and $updated[0].handlingResult -eq "已完成处理") "handling result saved"
    $anonymousEvents = Invoke-CvsApi "GET" "/api/abnormal-events" $null $null
    Assert-Status $anonymousEvents 401 "abnormal event list requires login"

    $report = Invoke-CvsApi "GET" "/api/reports/statistics" $adminToken $null
    Assert-Status $report 200 "report statistics"
    Assert-True ($report.Json.data.abnormalEventCount -ge 2) "report abnormal event count"
    $guardReport = Invoke-CvsApi "GET" "/api/reports/statistics" $guardToken $null
    Assert-Status $guardReport 403 "guard cannot view reports"
    $guardExport = Invoke-CvsApi "GET" "/api/export/visits.csv" $guardToken $null
    Assert-Status $guardExport 403 "guard cannot export"
    $oldBlacklist = Invoke-CvsApi "GET" "/api/blacklist" $adminToken $null
    Assert-Status $oldBlacklist 404 "blacklist API removed"

    $exportArgs = @(
        "-s", "-S", "-o", $exportPath,
        "-H", "Authorization: Bearer $adminToken",
        "$base/api/export/visits.csv"
    )
    & curl.exe @exportArgs
    Assert-True ($LASTEXITCODE -eq 0) "export request"
    Assert-True (Test-Path -LiteralPath $exportPath) "export file exists"
    $bytes = [System.IO.File]::ReadAllBytes($exportPath)
    Assert-True ($bytes.Length -gt 3) "export file not empty"
    Assert-True ($bytes[0] -eq 0xEF -and $bytes[1] -eq 0xBB -and $bytes[2] -eq 0xBF) "export has UTF-8 BOM"
    $exportText = [System.IO.File]::ReadAllText($exportPath, [System.Text.Encoding]::UTF8)
    Assert-True ($exportText -match "车牌号") "export includes license plate"
    Assert-True ($exportText -notmatch "证件号") "export excludes ID card"

    $xlsxArgs = @(
        "-s", "-S", "-o", $xlsxPath,
        "-H", "Authorization: Bearer $adminToken",
        "$base/api/export/visits.xlsx"
    )
    & curl.exe @xlsxArgs
    Assert-True ($LASTEXITCODE -eq 0) "xlsx export request"
    Assert-True (Test-Path -LiteralPath $xlsxPath) "xlsx export file exists"
    $xlsxBytes = [System.IO.File]::ReadAllBytes($xlsxPath)
    Assert-True ($xlsxBytes.Length -gt 4) "xlsx export not empty"
    Assert-True ($xlsxBytes[0] -eq 0x50 -and $xlsxBytes[1] -eq 0x4B) "xlsx export is ZIP format"
    Copy-Item -LiteralPath $xlsxPath -Destination $xlsxZip -Force
    Expand-Archive -LiteralPath $xlsxZip -DestinationPath $xlsxExtract -Force
    $workbookXml = Get-Content -LiteralPath (Join-Path $xlsxExtract "xl\workbook.xml") -Raw -Encoding UTF8
    Assert-True ($workbookXml -match "访客表") "workbook has visitor sheet"
    Assert-True ($workbookXml -match "异常事件表") "workbook has abnormal-event sheet"
    $sheet2Xml = Get-Content -LiteralPath (Join-Path $xlsxExtract "xl\worksheets\sheet2.xml") -Raw -Encoding UTF8
    Assert-True ($sheet2Xml -match "访客发生口角") "abnormal-event sheet has event data"

    Write-Host "WEB_API_SMOKE_PASS: final visitor features, name+phone autofill, cascade resident data, abnormal events, two-sheet export, no blacklist, auth/role checks passed."
}
finally {
    if ($serverProcess -and -not $serverProcess.HasExited) {
        Stop-Process -Id $serverProcess.Id -Force -ErrorAction SilentlyContinue
    }
}

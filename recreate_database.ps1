
$ErrorActionPreference = "Stop"

Write-Host "Library Management database recreation"
Write-Host "====================================="

$mysql = $null

$candidates = @(
    "C:\msys64\ucrt64\bin\mysql.exe",
    "C:\msys64\mingw64\bin\mysql.exe"
)

foreach ($candidate in $candidates) {
    if (Test-Path $candidate) {
        $mysql = $candidate
        break
    }
}

if (-not $mysql) {
    $cmd = Get-Command mysql.exe -ErrorAction SilentlyContinue
    if ($cmd) {
        $mysql = $cmd.Source
    }
}

if (-not $mysql) {
    Write-Host "ERROR: mysql.exe was not found."
    Write-Host "Install the MariaDB/MySQL client or add it to PATH."
    exit 1
}

Write-Host "Using MySQL client: $mysql"
Write-Host ""
Write-Host "WARNING: This will DROP and recreate the Library Management tables."
Write-Host "Database: DIATM_LIB"
Write-Host ""

$sqlFile = Join-Path $PSScriptRoot "database_recreate.sql"

if (-not (Test-Path $sqlFile)) {
    Write-Host "ERROR: database_recreate.sql was not found."
    exit 1
}

$securePassword = Read-Host "Enter Aiven MySQL password" -AsSecureString
$ptr = [Runtime.InteropServices.Marshal]::SecureStringToBSTR($securePassword)

try {
    $password = [Runtime.InteropServices.Marshal]::PtrToStringAuto($ptr)

    $env:MYSQL_PWD = $password

    & $mysql `
        --default-character-set=utf8mb4 `
        -u avnadmin `
        -h mysql-shivam-techroumer3-01cb.i.aivencloud.com `
        -P 26306 `
        --ssl-mode=REQUIRED `
        -e "SOURCE $($sqlFile -replace '\\','/');"

    if ($LASTEXITCODE -ne 0) {
        throw "Database recreation failed."
    }

    Write-Host ""
    Write-Host "Database recreation completed successfully." -ForegroundColor Green
}
finally {
    $env:MYSQL_PWD = $null

    if ($ptr -ne [IntPtr]::Zero) {
        [Runtime.InteropServices.Marshal]::ZeroFreeBSTR($ptr)
    }
}
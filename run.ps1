$ErrorActionPreference = "Stop"

$project = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location -LiteralPath $project
$exe = Join-Path $project "build\library_web.exe"

if (-not (Test-Path $exe)) {
    Write-Host "Executable not found: $exe" -ForegroundColor Red
    Write-Host "Build it first with:"
    Write-Host '  cmake -G "MinGW Makefiles" -S . -B build'
    Write-Host '  cmake --build build'
    exit 1
}

$msysBins = @(
    "C:\msys64\ucrt64\bin",
    "C:\msys64\mingw64\bin"
) | Where-Object { Test-Path $_ }

if ($msysBins.Count -eq 0) {
    Write-Host "MSYS2 MinGW runtime was not found." -ForegroundColor Red
    Write-Host "Install MSYS2 MinGW/UCRT64 and make sure one of these exists:"
    Write-Host "  C:\msys64\ucrt64\bin"
    Write-Host "  C:\msys64\mingw64\bin"
    exit 1
}

$env:PATH = (($msysBins -join ";") + ";" + $env:PATH)
Write-Host "Using runtime: $($msysBins -join ', ')"
Write-Host "Starting Library Management..."
& $exe
exit $LASTEXITCODE

# install-vcpkg-slow.ps1
# 处理因为Azure NAT Gateway单个出口IP限制导致并发下载失败问题
function Invoke-VcpkgSlow {
    param([int]$DelaySeconds = 15)

    $projectRoot = Split-Path -Parent $PSScriptRoot
    $cacheDir = "C:\cache\vcpkg-cache"

    $env:VCPKG_MAX_CONCURRENCY = "1"
    $env:VCPKG_BINARY_SOURCES = "clear;files,$cacheDir,readwrite"

    if (-not (Test-Path -Path $cacheDir)) {
        New-Item -ItemType Directory -Path $cacheDir -Force | Out-Null
    }

    Write-Host "=== Starting cmake --preset linux with low concurrency ===" -ForegroundColor Cyan
    Write-Host "Project Root: $projectRoot" -ForegroundColor Gray
    Write-Host "Binary Cache: $cacheDir" -ForegroundColor Gray
    Write-Host "Max Concurrency: 1" -ForegroundColor Gray

    if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) {
        Write-Host "cmake command not found. Please ensure cmake is installed and in PATH." -ForegroundColor Red
        return
    }

    Push-Location $projectRoot
    try {
        cmake --preset linux
    } finally {
        Pop-Location
    }

    if ($LASTEXITCODE -eq 0) {
        Write-Host "Installation completed successfully." -ForegroundColor Green
    } else {
        Write-Host "Installation failed or partially completed. Check logs above." -ForegroundColor Yellow
    }

    Start-Sleep -Seconds $DelaySeconds
}

# 执行函数
Invoke-VcpkgSlow
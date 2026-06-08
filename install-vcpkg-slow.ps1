# install-vcpkg-slow.ps1
# 处理因为Azure NAT Gateway单个出口IP限制导致并发下载失败问题
function Invoke-VcpkgSlow {
    param([int]$DelaySeconds = 15)

    $env:VCPKG_MAX_CONCURRENCY = "1"
    $env:VCPKG_BINARY_SOURCES = "clear;files,C:\cache\vcpkg-cache,readwrite"

    Write-Host "=== Starting vcpkg install with low concurrency ===" -ForegroundColor Cyan
    Write-Host "Binary Cache: C:\cache\vcpkg-cache" -ForegroundColor Gray
    Write-Host "Max Concurrency: 1" -ForegroundColor Gray

    vcpkg install --keep-going

    if ($LASTEXITCODE -eq 0) {
        Write-Host "Installation completed successfully." -ForegroundColor Green
    } else {
        Write-Host "Installation failed or partially completed. Check logs above." -ForegroundColor Yellow
    }

    Start-Sleep -Seconds $DelaySeconds
}

# 执行函数
Invoke-VcpkgSlow
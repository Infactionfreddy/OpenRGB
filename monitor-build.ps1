Write-Host "Monitoring OpenRGB Build..." -ForegroundColor Cyan
Write-Host "Press Ctrl+C to stop monitoring`n" -ForegroundColor Gray

$objPath = "C:\Programming\HS80_OpenRGB_HEADSET_CONTROL\openrgb\_intermediate_release\.obj"
$releaseExe = "C:\Programming\HS80_OpenRGB_HEADSET_CONTROL\openrgb\release\OpenRGB.exe"
$detectorObj = "$objPath\qt\DetectorTableModel.obj"
$lastCount = 0

while ($true) {
    $objCount = (Get-ChildItem $objPath -Recurse -Filter "*.obj" -ErrorAction SilentlyContinue).Count
    
    if ($objCount -ne $lastCount) {
        $timestamp = Get-Date -Format "HH:mm:ss"
        Write-Host "[$timestamp] Object files: $objCount" -ForegroundColor Yellow
        $lastCount = $objCount
        
        # Check for DetectorTableModel.obj specifically
        if (Test-Path $detectorObj) {
            Write-Host "[$timestamp] ✓ DetectorTableModel.obj CREATED!" -ForegroundColor Green
        }
    }
    
    # Check if build finished
    if (Test-Path $releaseExe) {
        $timestamp = Get-Date -Format "HH:mm:ss"
        Write-Host "`n[$timestamp] ✓✓✓ BUILD SUCCESSFUL! ✓✓✓" -ForegroundColor Green
        $file = Get-Item $releaseExe
        Write-Host "OpenRGB.exe Size: $($file.Length) bytes" -ForegroundColor Green
        break
    }
    
    Start-Sleep -Seconds 5
}

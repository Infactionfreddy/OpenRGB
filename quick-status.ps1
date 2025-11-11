$objPath = "C:\Programming\HS80_OpenRGB_HEADSET_CONTROL\openrgb\_intermediate_release\.obj"
$releaseExe = "C:\Programming\HS80_OpenRGB_HEADSET_CONTROL\openrgb\release\OpenRGB.exe"
$detectorObj = "$objPath\qt\DetectorTableModel.obj"

Write-Host "=== Quick Build Status ===" -ForegroundColor Cyan

$objCount = (Get-ChildItem $objPath -Recurse -Filter "*.obj" -ErrorAction SilentlyContinue).Count
Write-Host "Object files compiled: $objCount" -ForegroundColor Yellow

if (Test-Path $detectorObj) {
    Write-Host "✓ DetectorTableModel.obj EXISTS!" -ForegroundColor Green
} else {
    Write-Host "- DetectorTableModel.obj: waiting..." -ForegroundColor Gray
}

if (Test-Path $releaseExe) {
    Write-Host "`n✓✓✓ BUILD SUCCESSFUL! ✓✓✓" -ForegroundColor Green
    $file = Get-Item $releaseExe
    Write-Host "Size: $([math]::Round($file.Length/1MB, 2)) MB" -ForegroundColor Green
    Write-Host "Path: $($file.FullName)" -ForegroundColor Green
} else {
    Write-Host "`nBuild still in progress..." -ForegroundColor Gray
}

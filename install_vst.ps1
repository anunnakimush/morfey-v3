# Скрипт установки VST3 плагина Morfey в C:\Program Files\Common Files\vst_new
# Запускать с правами администратора!

$vst3Source = "C:\morfey_v3\build\VST3\Release\morfey_v3.vst3"
$vst3Dest = "C:\Program Files\Common Files\vst_new\morfey_v3.vst3"

Write-Host "=== Morfey VST3 Installer ===" -ForegroundColor Cyan
Write-Host ""

# Проверка прав администратора
if (-NOT ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole] "Administrator")) {
    Write-Host "ERROR: Требуются права администратора!" -ForegroundColor Red
    Write-Host "Запустите PowerShell от имени администратора и повторите." -ForegroundColor Yellow
    pause
    exit 1
}

# Проверка что плагин собран
if (-not (Test-Path $vst3Source)) {
    Write-Host "ERROR: Плагин не найден: $vst3Source" -ForegroundColor Red
    Write-Host "Сначала соберите проект: cmake --build build --config Release" -ForegroundColor Yellow
    pause
    exit 1
}

# Создать директорию vst_new
Write-Host "Создаём директорию: C:\Program Files\Common Files\vst_new" -ForegroundColor Yellow
New-Item -ItemType Directory -Path "C:\Program Files\Common Files\vst_new" -Force | Out-Null

# Удалить старую версию если есть
if (Test-Path $vst3Dest) {
    Write-Host "Удаляем старую версию..." -ForegroundColor Yellow
    Remove-Item -Path $vst3Dest -Recurse -Force
}

# Копировать плагин
Write-Host "Копируем VST3 плагин..." -ForegroundColor Yellow
Copy-Item -Path $vst3Source -Destination $vst3Dest -Recurse -Force

# Проверка успеха
if (Test-Path "$vst3Dest\Contents\x86_64-win\morfey_v3.vst3") {
    Write-Host ""
    Write-Host "✓ УСПЕШНО!" -ForegroundColor Green
    Write-Host "VST3 установлен в: $vst3Dest" -ForegroundColor Green
    Write-Host ""
    Write-Host "Перезапустите вашу DAW для обнаружения плагина." -ForegroundColor Cyan
} else {
    Write-Host ""
    Write-Host "✗ ОШИБКА: Установка не удалась!" -ForegroundColor Red
}

Write-Host ""
pause

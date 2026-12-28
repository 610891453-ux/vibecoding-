@echo off
setlocal
powershell.exe -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $dir=[Environment]::GetFolderPath('Startup'); $path=Join-Path $dir 'NCEPU-CampusLogin.lnk'; if(Test-Path -LiteralPath $path){Remove-Item -LiteralPath $path}"
if errorlevel 1 (echo Failed to disable startup.) else (echo Startup disabled.)
pause

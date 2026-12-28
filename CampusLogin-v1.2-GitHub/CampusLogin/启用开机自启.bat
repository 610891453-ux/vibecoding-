@echo off
setlocal
set "APP=%~dp0CampusLogin.exe"
powershell.exe -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; if(!(Test-Path -LiteralPath $env:APP)){throw 'CampusLogin.exe missing'}; $dir=[Environment]::GetFolderPath('Startup'); $path=Join-Path $dir 'NCEPU-CampusLogin.lnk'; $link=(New-Object -ComObject WScript.Shell).CreateShortcut($path); $link.TargetPath=$env:APP; $link.WorkingDirectory=[IO.Path]::GetDirectoryName($env:APP); $link.Arguments=''; $link.Save(); if(!(Test-Path -LiteralPath $path)){throw 'Shortcut missing'}"
if errorlevel 1 (echo Failed to enable startup.) else (echo Startup enabled.)
pause

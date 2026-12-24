@echo off
setlocal
rem Usage: bundle-prerelease.bat [3.0pre54]
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File "%~dp0Builds\VisualStudio2010\bundle-prerelease.ps1" %*
exit /b %errorlevel%

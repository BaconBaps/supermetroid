@echo off
setlocal
cd /d "%~dp0"
if not exist "D:\" (
  echo This builder needs a writable D drive.
  goto failed
)
py -3.12 -V >nul 2>&1
if errorlevel 1 (
  echo Python 3.12 with the Windows launcher is required.
  choice /m "Install Python 3.12 with WinGet"
  if not errorlevel 1 goto failed
  if errorlevel 2 goto failed
  winget install --exact --id Python.Python.3.12 --source winget
  if errorlevel 1 goto failed
  echo Reopen this file after Python setup finishes.
  pause
  exit /b 1
)
py -3.12 "tools\windows_lighting.py"
if errorlevel 1 goto failed
exit /b 0
:failed
echo Setup stopped. Check the message above.
pause
exit /b 1

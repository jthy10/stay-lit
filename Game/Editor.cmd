@echo off
setlocal
set "UE=D:\Epic Games\UE_5.9\Engine"
set "PROJECT=%~dp0StayLit.uproject"
if not exist "%UE%\Binaries\Win64\UnrealEditor.exe" (
  echo Unreal Engine 5.9 was not found on D. Edit the UE path in this file.
  pause
  exit /b 1
)
if not exist "%~dp0Binaries\Win64\UnrealEditor-StayLit.dll" (
  call "%UE%\Build\BatchFiles\Build.bat" StayLitEditor Win64 Development "-Project=%PROJECT%" -WaitMutex -MaxParallelActions=1 -NoUBA -NoUBALocal
  if errorlevel 1 (
    pause
    exit /b 1
  )
)
start "" "%UE%\Binaries\Win64\UnrealEditor.exe" "%PROJECT%"

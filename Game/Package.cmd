@echo off
setlocal
set "UE=D:\Epic Games\UE_5.9\Engine"
set "PROJECT=%~dp0StayLit.uproject"
set "UE-LocalDataCachePath=%~dp0DerivedDataCache"
if not exist "%UE-LocalDataCachePath%" mkdir "%UE-LocalDataCachePath%"
for %%T in (StayLitEditor StayLit) do (
  call "%UE%\Build\BatchFiles\Build.bat" %%T Win64 Development "-Project=%PROJECT%" -WaitMutex -MaxParallelActions=1 -NoUBA -NoUBALocal
  if errorlevel 1 goto failed
)
call "%UE%\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=%PROJECT%" -noP4 -unattended -platform=Win64 -clientconfig=Development -nocompile -nocompileeditor -skipbuildeditor -cook -iterativecooking -stage -pak -iostore -package -archive "-archivedirectory=%~dp0Builds" "-AdditionalCookerOptions=-DDC=(InstalledEnginePak,Local) -noshaderworker -ini:Engine:[/Script/Engine.RendererSettings]:r.RayTracing.Enable=1" -utf8output -NoXGE
if errorlevel 1 goto failed
robocopy "%~dp0Tools" "%~dp0Builds\Windows\StayLit\Binaries\Win64\Tools" /E /R:1 /W:2
if errorlevel 8 goto failed
copy "%~dp0PLAY.txt" "%~dp0Builds\Windows\PLAY.txt"
copy "%~dp0CREDITS.txt" "%~dp0Builds\Windows\CREDITS.txt"
copy "%~dp0NOTICES.txt" "%~dp0Builds\Windows\NOTICES.txt"
echo Ready in Builds\Windows
pause
exit /b 0
:failed
echo Build failed. Check the messages above.
pause
exit /b 1

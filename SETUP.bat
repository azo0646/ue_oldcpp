@echo off
setlocal EnableExtensions
cd /d "%~dp0"
set "PROJECT=%~dp0RobotLearning.uproject"
if not defined UE56_ROOT set "UE56_ROOT=%ProgramFiles%\Epic Games\UE_5.6"
if not exist "%UE56_ROOT%\Engine\Build\BatchFiles\Build.bat" set /p "UE56_ROOT=Enter UE_5.6 installation folder (without quotes): "
if not exist "%UE56_ROOT%\Engine\Build\BatchFiles\Build.bat" goto :noengine
if not exist "%UE56_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" goto :noengine
call "%UE56_ROOT%\Engine\Build\BatchFiles\Build.bat" RobotLearningEditor Win64 Development -Project="%PROJECT%" -WaitMutex -NoHotReloadFromIDE
if errorlevel 1 goto :failed
echo Build succeeded. Open Window ^> Output Log and run RobotLearning.Generate.
start "" "%UE56_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" "%PROJECT%"
exit /b 0
:noengine
echo ERROR: Unreal Engine 5.6 not found.
pause
exit /b 2
:failed
echo ERROR: Build failed. Copy the first error and UnrealBuildTool log.
pause
exit /b 1

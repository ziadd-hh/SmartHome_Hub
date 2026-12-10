@echo off
rem Builds SmartHomeHub.exe with the Visual Studio C++ compiler.
rem Usage:  build.bat          (build)
rem         build.bat test     (build, then run the self-test)
setlocal
set "ROOT=%~dp0"

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
  echo Visual Studio was not found. Install "Desktop development with C++".
  exit /b 1
)
set "VSPATH="
"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath > "%TEMP%\smarthome_vspath.txt"
set /p VSPATH=<"%TEMP%\smarthome_vspath.txt"
del "%TEMP%\smarthome_vspath.txt" >nul 2>&1
if not defined VSPATH (
  echo The C++ tools of Visual Studio are not installed.
  exit /b 1
)
set "PATH=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer;%PATH%"
set "VSCMD_START_DIR=%ROOT%"
call "%VSPATH%\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d "%ROOT%"


cl /nologo /std:c++17 /EHsc /O2 /W3 /utf-8 /Fo"%TEMP%\\" /Fe"SmartHomeHub.exe" backend\main.cpp
if errorlevel 1 (
  echo.
  echo Build FAILED.
  exit /b 1
)
echo.
echo Build OK: SmartHomeHub.exe

if /i "%~1"=="test" "%ROOT%SmartHomeHub.exe" --selftest

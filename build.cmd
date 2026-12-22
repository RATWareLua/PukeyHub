@echo off
rem Incremental build: build.cmd [target ...]. Without targets: the DLL and the tests.
rem Two threads and a lowered priority, so that the computer stays responsive.
setlocal
set VSCMD_SKIP_SENDTELEMETRY=1
if not defined VSCMD_VER (
  for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -property installationPath`) do set "VS=%%i"
)
if not defined VSCMD_VER call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul
set "TARGETS="
if not "%~1"=="" set "TARGETS=--target %*"
rem Configuring is needed once: ninja runs cmake again by itself when CMakeLists.txt changes.
if not exist "%~dp0build\build.ninja" (
  cmake -S "%~dp0." -B "%~dp0build" -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo >nul || exit /b 1
)
start "" /b /wait /belownormal cmake --build "%~dp0build" -j 2 %TARGETS%
exit /b %ERRORLEVEL%

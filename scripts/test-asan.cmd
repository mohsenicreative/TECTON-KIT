@rem SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
@rem SPDX-License-Identifier: Apache-2.0

@echo off
setlocal
set "vs="
set "locator=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%locator%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.ASAN Microsoft.VisualStudio.Component.VC.Tools.x86.x64 Microsoft.VisualStudio.Component.VC.CMake.Project -property installationPath`) do set "vs=%%i"
if not defined vs exit /b 1
call "%vs%\VC\Auxiliary\Build\vcvarsall.bat" x64
if errorlevel 1 exit /b 1
set "tools=%vs%\Common7\IDE\CommonExtensions\Microsoft\CMake"
set "PATH=%tools%\CMake\bin;%tools%\Ninja;%PATH%"
cd /d "%~dp0.."
cmake -S . -B out\asan -G Ninja -DTECTON_ASAN=ON -DTECTON_MAX2027=OFF -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_MSVC_DEBUG_INFORMATION_FORMAT=Embedded
if errorlevel 1 exit /b 1
cmake --build out\asan
if errorlevel 1 exit /b 1
ctest --test-dir out\asan --output-on-failure --no-tests=error

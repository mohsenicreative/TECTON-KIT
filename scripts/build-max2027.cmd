@rem SPDX-FileCopyrightText: 2026 Mohammadreza Mohseni
@rem SPDX-License-Identifier: Apache-2.0
@rem TECTON KIT | Original author: Mohammadreza Mohseni
@rem https://github.com/mohsenicreative/TECTON-KIT

@echo off
setlocal
set "tkvs="
set "locator=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%locator%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.14.38.17.8.x86.x64 Microsoft.VisualStudio.Component.VC.CMake.Project -property installationPath`) do set "tkvs=%%i"
if not defined tkvs exit /b 1
call "%tkvs%\VC\Auxiliary\Build\vcvarsall.bat" x64 10.0.19041.0 -vcvars_ver=14.38.33130
if not "%errorlevel%"=="0" exit /b 1
set "tools=%tkvs%\Common7\IDE\CommonExtensions\Microsoft\CMake"
set "PATH=%tools%\CMake\bin;%tools%\Ninja;%PATH%"
cd /d "%~dp0.."
cmake -S . -B out\max2027 -G Ninja -DTECTON_MAX2027=ON -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_MSVC_DEBUG_INFORMATION_FORMAT=Embedded %*
if not "%errorlevel%"=="0" exit /b 1
cmake --build out\max2027
if not "%errorlevel%"=="0" exit /b 1
ctest --test-dir out\max2027 --output-on-failure --no-tests=error

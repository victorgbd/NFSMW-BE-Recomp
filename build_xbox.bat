@echo off
rem Need for Speed: Most Wanted Black Edition for Xbox One / Xbox Series in Dev Mode (UWP, Direct3D 12).
rem
rem   build_xbox.bat            the whole pipeline: xbe, recompiler, recompile, UWP build, package folder
rem   build_xbox.bat recomp     stops after the recompile (generated\game)
rem   build_xbox.bat app        only the UWP build and the package folder (host code changed)
rem
rem Needs Visual Studio 2022 or newer with the C++ tools, its Clang component and the Windows 10/11 SDK (10.0.26100),
rem and Python for taking default.xbe out of the disc image in iso\ or assets\.
setlocal
cd /d "%~dp0"
set "STEP=%~1"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
if not defined VSDIR (echo Visual Studio with the C++ tools was not found. & exit /b 1)
set "LLVM=%VSDIR%\VC\Tools\Llvm\x64\bin"
if not exist "%LLVM%\clang-cl.exe" (echo Visual Studio's Clang component is missing ^(C++ Clang tools for Windows^). & exit /b 1)
set "PATH=%LLVM%;%VSDIR%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;%VSDIR%\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja;%PATH%"
set "TOOLS=%CD%\out\build\xbox-tools"
set "UWP=%CD%\out\build\xbox-uwp"
if /i "%STEP%"=="app" goto :app

echo [1/5] default.xbe
if exist assets\default.xbe goto :havexbe
set "ISO="
for %%f in (assets\*.iso iso\*.iso) do if not defined ISO set "ISO=%%f"
if not defined ISO (echo Put the USA Black Edition disc image in iso\ or default.xbe in assets\. & exit /b 1)
if not exist assets mkdir assets
python -I tools\xdvdfs.py "%ISO%" default.xbe assets\default.xbe || exit /b 1
:havexbe

echo [2/5] Recompiler
setlocal
call "%VSDIR%\VC\Auxiliary\Build\vcvarsall.bat" x64 >nul || exit /b 1
cmake -S tools -B "%TOOLS%" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang-cl -DCMAKE_CXX_COMPILER=clang-cl >nul || exit /b 1
cmake --build "%TOOLS%" || exit /b 1
set /p SDK=<"%TOOLS%\sdk_dir.txt"
set "SDK=%SDK:/=\%"
findstr /b /l /c:"[symbols]" config\game.toml >nul 2>nul || ("%TOOLS%\xbe_symbols.exe" assets\default.xbe "%SDK%\xdk" --out config\game.toml || exit /b 1)

echo [3/5] Recompiling default.xbe into generated\game
"%TOOLS%\xbe_recomp.exe" config\game.toml --xdk "%SDK%\xdk" >nul || exit /b 1
endlocal
if /i "%STEP%"=="recomp" (echo Recompiled. & exit /b 0)

:app
echo [4/5] UWP build (x64, Store CRT): the recompiled code takes a long while the first time
rem "store" puts the Store CRT (vcruntime140_app) in LIB; everything links against WindowsApp.lib, the API set a UWP
rem app may import. -march=btver2: the Xbox One's Jaguar (SSE4.2, AVX, no AVX2); -mno-sse4a keeps the binary
rem runnable on Intel PCs for testing.
call "%VSDIR%\VC\Auxiliary\Build\vcvarsall.bat" x64 store >nul || exit /b 1
if not exist "%UWP%\build.ninja" (
  cmake -S . -B "%UWP%" -G Ninja -DCMAKE_BUILD_TYPE=Release -DXBE_UWP=ON -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY ^
    -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ ^
    "-DCMAKE_C_FLAGS=-march=btver2 -mno-sse4a" "-DCMAKE_CXX_FLAGS=-march=btver2 -mno-sse4a" ^
    "-DCMAKE_C_STANDARD_LIBRARIES=-lWindowsApp -loldnames" "-DCMAKE_CXX_STANDARD_LIBRARIES=-lWindowsApp -loldnames" || exit /b 1
)
cmake --build "%UWP%" --target main || exit /b 1

echo [5/5] Package folder
powershell -NoProfile -ExecutionPolicy Bypass -File uwp\package.ps1 || exit /b 1
echo.
echo   Built: out\build\xbox-uwp\package (register on this PC: uwp\package.ps1 -Register;
echo   signed .msix for the console's Device Portal: uwp\package.ps1 -Sign). See docs\xbox.md.
exit /b 0

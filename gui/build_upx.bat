@echo off
setlocal
set VSDIR=C:\Program Files\Microsoft Visual Studio\18\Community
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul
set CM=%VSDIR%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe
set NJ=%VSDIR%\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe
cd /d "%~dp0\.."
set "DIR=build\mingw-rel"
set "GXX="
for %%i in (g++.exe) do set "GXX=%%~$PATH:i"
if not defined GXX goto msvc

rem --- GCC (MinGW-w64): --misa77 yalnizca GCC/Clang ile derlenebiliyor ---
for %%i in ("%GXX%") do set "GDIR=%%~dpi"
"%CM%" -S . -B %DIR% -G Ninja -DCMAKE_MAKE_PROGRAM="%NJ%" -DCMAKE_BUILD_TYPE=Release -DUPX_CONFIG_DISABLE_WERROR=ON -DCMAKE_C_COMPILER="%GDIR%gcc.exe" -DCMAKE_CXX_COMPILER="%GDIR%g++.exe" -DCMAKE_EXE_LINKER_FLAGS="-static -s" || exit /b 1
goto build

:msvc
echo UYARI: g++ bulunamadi, MSVC kullaniliyor. Bu derlemede --misa77 calismaz.
set "DIR=build\ninja-rel"
"%CM%" -S . -B %DIR% -G Ninja -DCMAKE_MAKE_PROGRAM="%NJ%" -DCMAKE_BUILD_TYPE=Release -DUPX_CONFIG_DISABLE_WERROR=ON -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded || exit /b 1

:build
"%CM%" --build %DIR% --config Release || exit /b 1
copy /y %DIR%\upx.exe build\upx.exe >nul || exit /b 1
dir /b /s build\upx.exe

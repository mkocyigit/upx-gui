@echo off
setlocal
set VSDIR=C:\Program Files\Microsoft Visual Studio\18\Community
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul
set CM=%VSDIR%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe
set NJ=%VSDIR%\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe
cd /d "%~dp0\.."
"%CM%" -S . -B build\ninja-rel -G Ninja -DCMAKE_MAKE_PROGRAM="%NJ%" -DCMAKE_BUILD_TYPE=Release -DUPX_CONFIG_DISABLE_WERROR=ON -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded || exit /b 1
"%CM%" --build build\ninja-rel --config Release || exit /b 1
dir /b /s build\ninja-rel\upx.exe

@echo off
rem ---------------------------------------------------------------
rem  UPX Packer GUI - derleme betigi (MSVC)
rem  Sonuc: gui\UpxPacker.exe  (tek dosya, upx.exe gomulu)
rem ---------------------------------------------------------------
setlocal
cd /d "%~dp0"

set "VSDIR=C:\Program Files\Microsoft Visual Studio\18\Community"
if not exist "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" (
  for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
)
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul || (echo MSVC bulunamadi & exit /b 1)

rem --- 1) ikon ---
if not exist app.ico (
  powershell -NoProfile -ExecutionPolicy Bypass -File make_icon.ps1 || exit /b 1
)

rem --- 2) gomulecek upx.exe ---
if not exist upx.exe (
  if exist "..\build\ninja-rel\upx.exe" (
     copy /y "..\build\ninja-rel\upx.exe" upx.exe >nul
  ) else (
     echo upx.exe bulunamadi. Once "build_upx.bat" calistirin
     echo veya hazir upx.exe dosyasini bu klasore kopyalayin.
     exit /b 1
  )
  rem gomulecek kopyayi kendisiyle sikistir (boyut ~3MB -> ~1MB)
  if exist "..\build\ninja-rel\upx.exe" ("..\build\ninja-rel\upx.exe" --best --lzma -q upx.exe >nul 2>&1)
)

rem --- 3) kaynaklar ---
rc /nologo /fo upxgui.res upxgui.rc || exit /b 1

rem --- 4) derleme ---
cl /nologo /std:c++17 /O2 /GL /MT /EHsc /W3 /utf-8 ^
   /DUNICODE /D_UNICODE /DWIN32_LEAN_AND_MEAN /DNDEBUG ^
   upxgui.cpp upxgui.res /Fe:UpxPacker.exe ^
   /link /LTCG /SUBSYSTEM:WINDOWS /MANIFEST:NO ^
   /OPT:REF /OPT:ICF || exit /b 1

del /q *.obj upxgui.res 2>nul
echo.
echo ==============================================
echo  Hazir:  %CD%\UpxPacker.exe
echo ==============================================
dir /b UpxPacker.exe

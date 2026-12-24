@echo off
setlocal
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto missing
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -find Common7\Tools\VsDevCmd.bat`) do set "VSDEV=%%i"
if not exist "%VSDEV%" goto missing
call "%VSDEV%" -arch=x64 -host_arch=x64 >nul
if errorlevel 1 exit /b 1
cl /nologo /LD /EHsc /O2 /std:c++20 /DWIN32_LEAN_AND_MEAN InventoryBridge.cpp /link /OUT:InventoryBridge.dll winhttp.lib
if errorlevel 1 exit /b 1
echo Plugin creado: %CD%\InventoryBridge.dll
exit /b 0
:missing
echo No encuentro las herramientas de compilacion de Visual Studio.
exit /b 1

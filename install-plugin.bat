@echo off
setlocal
cd /d "%~dp0"
set /p "GAME_DIR=Ruta de la carpeta principal de Fallout 4: "
if not exist "%GAME_DIR%\Fallout4.exe" (
  echo No encontre Fallout4.exe en esa ruta.
  pause
  exit /b 1
)
if not exist "%GAME_DIR%\Data\F4SE\Plugins" mkdir "%GAME_DIR%\Data\F4SE\Plugins"
copy /Y "plugin\InventoryBridge.dll" "%GAME_DIR%\Data\F4SE\Plugins\InventoryBridge.dll" >nul
if errorlevel 1 (
  echo No pude copiar la DLL. Cierra Fallout 4 y vuelve a intentarlo.
  pause
  exit /b 1
)
echo Plugin instalado. Inicia el juego con f4se_loader.exe.
pause

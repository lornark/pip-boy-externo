@echo off
setlocal
cd /d "%~dp0"
where node >nul 2>nul
if errorlevel 1 (
  echo Necesitas instalar Node.js para iniciar el puente.
  pause
  exit /b 1
)
echo Iniciando el puente para esta PC y la tablet en la misma Wi-Fi...
echo Si Windows pregunta, permite el acceso en redes privadas.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0restart-pipboy-server.ps1"
if errorlevel 1 (
  echo No pude preparar el puerto 47831. Revisa el mensaje anterior.
  pause
  exit /b 1
)
set F4IC_HOST=0.0.0.0
set F4IC_DISCOVERY=1
node server.js
if errorlevel 1 (
  echo.
  echo Si aparece EADDRINUSE, hay otra instancia usando el puerto 47831.
  echo Cierra esa instancia y vuelve a iniciar este archivo.
  pause
)


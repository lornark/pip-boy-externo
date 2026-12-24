@echo off
setlocal
cd /d "%~dp0"
where node >nul 2>nul
if errorlevel 1 (
  echo Necesitas instalar Node.js en la PC para iniciar el puente.
  pause
  exit /b 1
)
echo Iniciando el panel para que lo abra una tablet en la misma Wi-Fi...
echo Si Windows pregunta, permite el acceso solo en redes privadas.
set F4IC_HOST=0.0.0.0
set F4IC_DISCOVERY=1
node server.js
pause


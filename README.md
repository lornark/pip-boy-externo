# Pip-Boy Externo para Fallout 4

Panel complementario para consultar en una segunda pantalla el inventario, contenedores, estado y equipo del personaje. Es un proyecto comunitario no oficial, inspirado en la experiencia de consultar el Pip-Boy fuera del juego.

## Prueba rápida

La página pública es: **https://lornark.github.io/pip-boy-externo/**

La página se abre en el navegador de la misma PC donde corre Fallout 4 y se conecta únicamente al puente local de esa PC (`127.0.0.1:47831`). GitHub entrega los archivos de la página; el inventario y el estado del juego no se envían a GitHub.

## Requisitos

- Fallout 4 para Steam, runtime **1.11.240**.
- F4SE **0.7.9** compatible con ese runtime.
- Windows y Node.js para el panel local.

La DLL incluida está hecha para el runtime 1.11.240. Otras versiones necesitan una compilación compatible.

## Instalación

1. Instala F4SE para tu versión de Fallout 4.
2. Descarga este repositorio con **Code → Download ZIP** y extrae la carpeta.
3. Ejecuta `install-plugin.bat` y pega la ruta de la carpeta principal de Fallout 4. El instalador copia `InventoryBridge.dll` a `Data\F4SE\Plugins`.
4. Ejecuta `start.bat` para iniciar el puente local.
5. Inicia Fallout 4 con `f4se_loader.exe` y carga una partida.
6. Abre la página pública en ese mismo PC. También puedes usar el panel local en `http://127.0.0.1:47831`.

No uses la página desde otro dispositivo: por diseño, el puente solo escucha en tu propio PC. Si el navegador pregunta si permites acceso a la red local, permite la conexión para `lornark.github.io`.

## Privacidad

F4SE envía el estado del juego al servidor local de tu equipo. La página del navegador lo lee desde `127.0.0.1`; no hay cuenta, nube, telemetría ni carga de inventario a GitHub.

## Compilar el plugin

`plugin\build.bat` compila `plugin\InventoryBridge.cpp` para runtime 1.11.240 si tienes instaladas las herramientas de C++ de Visual Studio.

Este proyecto no está afiliado ni respaldado por Bethesda.

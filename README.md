# Pip-Boy Externo para Fallout 4

Panel complementario para consultar en una segunda pantalla el inventario, contenedores, estado y equipo del personaje. Es un proyecto comunitario no oficial, inspirado en la experiencia de consultar el Pip-Boy fuera del juego.

## Prueba rápida

La página pública es: **https://lornark.github.io/pip-boy-externo/**

La página pública se abre en el navegador de la misma PC donde corre Fallout 4. Para usar un dispositivo Android en la misma Wi-Fi, inicia `start.bat` en la PC y abre en la tablet la dirección de red local que muestra la ventana. El inventario y el estado del juego se quedan en tu red local.

## Requisitos

- Fallout 4 para Steam, runtime **1.11.240**.
- F4SE **0.7.9** compatible con ese runtime.
- Windows y Node.js en la PC que ejecuta Fallout 4.
- Android 6 o posterior con un navegador compatible, y la tablet conectada a la misma Wi-Fi que la PC.

La DLL incluida está hecha para el runtime 1.11.240. Otras versiones necesitan una compilación compatible.

## Instalación

1. Instala F4SE para tu versión de Fallout 4.
2. Descarga este repositorio con **Code → Download ZIP** y extrae la carpeta.
3. Ejecuta `install-plugin.bat` y pega la ruta de la carpeta principal de Fallout 4. El instalador copia `InventoryBridge.dll` a `Data\F4SE\Plugins`.
4. Ejecuta `start.bat` para iniciar el puente. Sirve para el panel local y para la tablet en la misma Wi-Fi; deja abierta esa ventana.
5. Inicia Fallout 4 con `f4se_loader.exe` y carga una partida.
6. En la PC abre `http://127.0.0.1:47831/`. En Android, toca **Buscar PC en Wi-Fi** en el APK o abre la dirección local `http://...:47831` que muestra la ventana. Deja abierto el puente mientras juegas.

La página pública de GitHub funciona en la PC local. Para Android, usa la búsqueda de red del APK o la dirección local mostrada por `start.bat`; así el navegador antiguo no necesita conectarse a la PC mediante la página HTTPS pública. Windows puede preguntar si permites conexiones: acepta solo en redes privadas de confianza. No compartas el enlace de red local con personas fuera de tu Wi-Fi.

### APK para Android 6+

Descarga e instala [PipBoyExterno-Android6.apk](android/PipBoyExterno-Android6.apk) en la tablet. En Android, permite la instalación desde la aplicación que usaste para abrir el archivo. Abre el APK y toca **Buscar PC en Wi-Fi**; elige la computadora encontrada para conectar. Ambos dispositivos deben estar en la misma red, y `start.bat` debe seguir abierto en la PC. También puedes escribir la dirección manualmente. El código fuente está en `android/`.

## Privacidad

F4SE envía el estado del juego al servidor local de la PC. El puente queda visible para dispositivos de la misma red Wi-Fi mientras su ventana siga abierta. No hay cuenta, nube, telemetría ni carga de inventario a GitHub.

## Compilar el plugin

`plugin\build.bat` compila `plugin\InventoryBridge.cpp` para runtime 1.11.240 si tienes instaladas las herramientas de C++ de Visual Studio.

Este proyecto no está afiliado ni respaldado por Bethesda.


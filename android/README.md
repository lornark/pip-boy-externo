# App Android

APK compatible desde Android 6 (API 23). La app muestra el panel alojado por el puente local de la PC; no ejecuta Fallout 4 ni el plugin en la tablet.

1. Instala `PipBoyExterno-Android6.apk`.
2. En la PC que ejecuta Fallout 4, inicia el puente con `start-android.bat`.
3. Conecta la tablet a la misma red Wi-Fi, abre la app y escribe la dirección local que muestra la PC, por ejemplo `192.168.1.25:47831`.
4. Toca **Conectar al juego**. La dirección queda guardada en la tablet.

Si Windows pregunta por el firewall, permite el acceso solo en redes privadas de confianza. El panel solo conecta con la dirección local que escribas.

El proyecto se puede abrir en Android Studio y compilar con **Build > Build APK(s)**. Está configurado con `minSdk 23` para Android 6.


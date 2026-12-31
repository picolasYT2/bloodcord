# BloodCord

Cliente de escritorio de Discord, no oficial, escrito en [Blood](https://github.com/anomalyco/blood) 0.0.28.
Porta por partes [RustCord](https://github.com/VRonGitHub/RustCord) (commit `c6241b21`).

> [!WARNING]
> - Usar un cliente no oficial con una cuenta de usuario va contra las normas de Discord, que puede suspender la cuenta.
> - El TLS y la criptografía de Blood son pre-alpha y no están auditados.
> - No está afiliado a Discord ni a RustCord.

## Estado

Primera versión. Lo probado se ha probado con el modo demo y con servidores falsos locales, **nunca con el
Discord real**.

| Parte | Estado |
|---|---|
| Ventana y proyecto | Hecho |
| Modelos, REST con límites de peticiones, gateway con heartbeat, resume y reconexión | Hecho |
| Servidores, canales, mensajes, historial, enviar mensajes y mensajes directos | Hecho |
| Modo demo, sin cuenta | Hecho |
| Entrar con código QR, en la página de Discord (ambos solo en Windows) o con token, y guardar la sesión en el Credential Manager de Windows | Hecho |

Todavía no hay: imágenes ni avatares, reacciones, editar, borrar o responder mensajes, hilos, foros, marcar como
leído en Discord, notificaciones, varias líneas al escribir, voz, vídeo, plugins ni temas.

## Seguridad

- El token solo se envía a `https://discord.com/api/v9` y a `wss://*.discord.gg`, siempre por TLS 1.3 y con el
  certificado comprobado contra los de Windows. No se siguen redirecciones.
- Con el código QR, la clave RSA la crea Windows (CNG) para ese inicio de sesión y se borra al acabar. BloodCord nunca
  pide la contraseña. La pasarela de Discord exige la cabecera `Origin: https://discord.com`, y BloodCord la envía ahí;
  en `User-Agent` sigue diciendo que es BloodCord.
- "Entrar en la página de Discord" abre `discord.com/login` en una ventana de Microsoft Edge WebView2, en modo privado y
  con un perfil temporal que se borra al cerrar. BloodCord no pone ni lee nada en la página: toma el token de la primera
  petición que ella misma hace a la API de Discord. La ventana no puede ir a otros sitios.
- El token no se muestra al escribirlo, no se escribe en ningún archivo ni registro, y en Windows lo cifra el
  Credential Manager (`BloodCord/token`), solo en ese PC. "Cerrar sesión" lo borra de ahí, pero no lo anula en Discord.
- BloodCord se identifica ante Discord como BloodCord. A diferencia de RustCord, no imita a un navegador, así que
  Discord puede distinguirlo de su cliente oficial. Si Discord pide un captcha, no lo
  resuelve ni lo esquiva: abre la página de inicio de sesión de Discord para que lo resuelvas tú.

## Cómo está hecho

| Paquete | Qué hace |
|---|---|
| `app` | La ventana. `state.blood` es la lógica, `view.blood` el dibujo, `demo.blood` la cuenta inventada |
| `pkg/discord` | El protocolo. `gateway.blood` y `ratelimit.blood` son lógica pura; `live.blood` y `rest.blood` usan la red |
| `pkg/qr` | Dibuja códigos QR |
| `pkg/keys` | Las claves RSA del inicio de sesión con QR |
| `pkg/weblogin` | La ventana con la página de inicio de sesión de Discord |
| `pkg/vault` | El Credential Manager de Windows |

## Compilar en Windows 11 x64

Hacen falta Blood 0.0.28, Clang y `lld-link` (el CI usa LLVM 21.1.8), y las
Visual Studio Build Tools con el SDK de Windows 11.

```powershell
blood check
blood lint
blood test
blood build app.main -o BloodCord.exe
```

Desde Linux no se puede generar el `.exe`: faltan las cabeceras y bibliotecas del SDK de Windows.
Lo compila el workflow de GitHub Actions, que lo deja como artefacto descargable.

## Compilar en Linux

`blood test` funciona sin tarjeta gráfica ni bibliotecas extra. Para abrir la ventana hacen falta
Clang 19, un driver Vulkan, `wgpu-native` v29 y las bibliotecas de desarrollo que enumera el
[README de `ui`](https://github.com/anomalyco/blood/blob/v0.0.28/pkg/ui/README.md#linux-install-wgpu-native-outside-the-system-search-paths).

## Licencia

[PolyForm Noncommercial 1.0.0](LICENSE): solo uso no comercial, conservando la línea `Required Notice`.

Incluye el SDK de Microsoft Edge WebView2, con [su propia licencia](pkg/weblogin/vendor/LICENSE.txt).

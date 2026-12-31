# BloodCord

Cliente de escritorio de Discord, no oficial, escrito en [Blood](https://github.com/anomalyco/blood) 0.0.28.
Porta por partes [RustCord](https://github.com/VRonGitHub/RustCord) (commit `c6241b21`).

> [!WARNING]
> - Usar un cliente no oficial con una cuenta de usuario va contra las normas de Discord, que puede suspender la cuenta.
> - El TLS y la criptografía de Blood son pre-alpha y no están auditados.
> - No está afiliado a Discord ni a RustCord.

## Estado

| Parte | Estado |
|---|---|
| 1. Proyecto y ventana mínima | Hecha y probada en Linux. El `.exe` lo genera y prueba el workflow `windows.yml` |
| 2. Modelos, REST con límites y gateway | Pendiente |
| 3. Interfaz: servidores, canales, mensajes y mensajes directos | Pendiente |
| 4. Modo demo | Pendiente |
| 5. Inicio de sesión y token en el Credential Manager de Windows | Pendiente |

Voz, vídeo, plugins y temas quedan para después.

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

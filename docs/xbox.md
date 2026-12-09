# Xbox One / Xbox Series (modo desarrollador)

Port de *Need for Speed: Most Wanted* Black Edition (Xbox original, USA, título 4541007B) a Xbox One y Xbox Series
como app UWP en modo desarrollador. Parte de [MostWanted-Android](https://github.com/RanggaCasper/MostWanted-Android)
(commit en `UPSTREAM_ANDROID_COMMIT`): el mismo código recompilado (`generated/game`), el mismo runtime del SDK
XboxXBE-Recomp (`sdk/`) y la misma capa del juego (`src/`). Cambia el host: `uwp/` en lugar de `native/`. El host
de Android y Linux (`native/`, `app/`, Gradle) ya no está en este repo; la tabla compara con el original.

| Pieza | Android / Linux (original) | Xbox (UWP) |
|---|---|---|
| Ventana y bucle | SDL3 (`native/main.cpp`) | CoreApplication / CoreWindow (`uwp/main_uwp.cpp`) |
| GPU | Vulkan (`native/vulkan.cpp`) | Direct3D 12 del SDK (`sdk/runtime/gpu/d3d12.cpp`), shaders DXBC con FXC |
| Mandos | SDL gamepad (`native/input.cpp`) | Windows.Gaming.Input (`uwp/input_uwp.cpp`) |
| Audio | SDL / AAudio | XAudio2 5.1 (`uwp/audio_uwp.cpp`) |
| Lanzador | ninguno (actividad Android) | ImGui antes del juego (`uwp/launcher_uwp.cpp`) |
| Memoria del invitado | mmap | placeholders: `VirtualAlloc2FromApp` + `MapViewOfFile3FromApp` |
| ISO en USB | ruta | `StorageFile` → `IStorageItemHandleAccess` (`uwp/files_uwp.cpp`) |

## Compilar

Requisitos: Visual Studio 2022 o posterior con las herramientas de C++, su componente Clang y el Windows SDK
10.0.26100; Python 3. La imagen del disco USA Black Edition en `iso/` (o `default.xbe` en `assets/`).

```bat
build_xbox.bat          :: todo: xbe, recompilador, recompilación, exe UWP, carpeta del paquete
build_xbox.bat recomp   :: solo hasta generated\game
build_xbox.bat app      :: solo el exe y el paquete (tras tocar uwp\, src\ o sdk\)
```

- El exe se compila con Clang contra el CRT de la Store (`vcvarsall x64 store`) y se enlaza con `WindowsApp.lib`.
  `-march=btver2 -mno-sse4a`: el Jaguar de la One (SSE4.2, AVX, sin AVX2), probable también en un PC Intel.
- La primera compilación del código recompilado (128 particiones) tarda bastante; luego solo se recompila lo tocado.
- `uwp\package.ps1` comprueba que cada importación del exe esté en `WindowsApp.lib` (si no, la consola no lo carga)
  y deja el paquete en `out\build\xbox-uwp\package`.

## Instalar en la consola

1. Activa el modo desarrollador en la Xbox (app *Dev Mode Activation*) y entra en *Dev Home*. Activa el
   *Device Portal* y apunta su dirección.
2. En el PC: `powershell -ExecutionPolicy Bypass -File uwp\package.ps1 -Sign`. Crea
   `out\build\xbox-uwp\mostwanted.msix` y su certificado `mostwanted.cer`.
3. En el Device Portal → *Add*, sube el `.msix`; como dependencia, `Microsoft.VCLibs.x64.14.00.appx` (está en el
   Windows SDK, `ExtensionSDKs\Microsoft.VCLibs\14.0\Appx\Retail\x64`) si la consola no la tiene.
4. En *Dev Home*, cambia el tipo de la app a **Game** (Ver detalles → App type): así tiene la memoria y la GPU de un
   juego, no las de una app.

Para probar en el mismo PC: `uwp\package.ps1 -Register` (necesita el modo desarrollador de Windows).

## Dónde va el juego

El paquete no lleva nada del juego. El lanzador (con la misma disposición que el de 360) lo elige así:

- La pestaña **Elegir juego** es un explorador: la carpeta de la app (`LocalState`), los USB y, en un PC, las letras
  de unidad (con el permiso de sistema de archivos). Una `.iso` se comprueba al elegirla; una carpeta con
  `default.xbe` junto a `NFS` ofrece **Usar esta carpeta (juego extraído)**.
- **Examinar...** abre el selector de archivos del sistema; la `.iso` elegida queda en la `FutureAccessList`.
- La primera vez, sin elección, toma `LocalState\game\`, la primera `.iso` de `LocalState` o la de un USB (raíz o
  carpeta `MostWanted`).

La comprobación es el SHA-1 de `default.xbe` contra `f636a16af04171089f879a4bed646e185c734233`. Con
**Arrancar directamente la próxima vez** marcado, el juego recordado arranca a los 3 s salvo que pulses un botón.

La pestaña **Gráficos** tiene la resolución de salida (automática = la de la pantalla; 720p a 4K en 16:9, 16:10, y
21:9 / 32:9 para monitores ultrapanorámicos y curvos, que se ven enteros con bandas), el **escalado** (bilineal,
AMD FSR 1.0 o solo nitidez) con la nitidez de FSR, el límite de fps, la sincronización vertical, el filtro anisótropo y
el marcador de FPS. FSR 1.0 (EASU + RCAS, escrito en HLSL en `gpu/d3d12.cpp`) sirve sobre todo con RENDER RESOLUTION
por debajo del 100 % en XBOX OPTIONS > GRAPHICS, donde también están UPSCALING y FSR SHARPNESS; sin escalar solo añade
el afilado. El lanzador está en diez idiomas, los del de 360 (inglés, español, portugués de Brasil, italiano, alemán,
francés, polaco, japonés, coreano y chino tradicional; textos en `uwp\launcher_texts.inc`): el de la consola, o el
elegido arriba a la derecha. Japonés, coreano y chino usan las fuentes del sistema (Yu Gothic, Malgun Gothic,
Microsoft JhengHei); sin ellas, inglés. La pestaña **Partidas** hace copias `.zip` de las
partidas en la consola (`LocalState\copias`) o en un USB (carpeta `NFSMW Black Edition`) y las restaura (antes guarda
las de ahora en `copias\antes_de_restaurar_*.zip`). El fondo y los iconos son los del port de 360 (`uwp\Assets`;
`fondo_lanzador.png` no va a git, es arte del juego); uno en `LocalState\fondo_lanzador.png` (1920x1080) tiene preferencia.

`LocalState` guarda también los ajustes (`mostwanted.toml`, `launcher.toml`), las partidas (`hdd\`), sus copias
(`backups\`, `copias\`), los logs (`logs\`) y los mods (`mods\`).

## Controles

- En el lanzador: A elegir, B atrás, LB / RB pestañas, Menú jugar.
- En el juego: LB / RB son el White / Black del juego y los gatillos LT / RT sus gatillos. Se pueden reasignar en
  XBOX OPTIONS > CONTROLES.
- **Vista + X** (F2 en el teclado) muestra u oculta el marcador de rendimiento, como el del port de 360: fps con
  color según el límite, ms, peor fotograma, 1 % bajo, gráfica, CPU (total y los 3 hilos más cargados) y GPU
  (timestamps del backend D3D12). Su posición es la de FPS COUNTER POSITION.
- **LS + RS** (pulsar los dos sticks) abre el panel de ajustes de ImGui (trucos). El menú OPCIONES del juego tiene
  **XBOX OPTIONS** con los ajustes del port (gráficos, mando, general).
- B nunca cierra la app: el botón atrás del sistema se captura.
- **Teclado** (en un PC, o uno USB en la consola), como el mando del jugador 1, con teclas fijas: flechas la cruceta
  (menús), W acelerar, S frenar, A / D girar, Enter o Espacio A, Esc o Retroceso B, Mayús B (nitro), X, C Y (mirar
  atrás), Q / E White / Black, P Start (pausa), Tab Back, I J K L el stick derecho. F10 abre el panel de trucos.

## Estado y pendientes

Hecho y compilando: host UWP, lanzador, entrada, audio, memoria del invitado, ISO desde USB, swap chain CoreWindow.
Sin probar todavía en una consola real.

Pendiente (orden aproximado):

- **Ganchos gráficos de Android que el D3D12 aún no tiene**: CAR REFLECTIONS OFF (cubo gris), ROAD REFLECTIONS OFF
  (negro), SHADOWS OFF (saltar el multiply de sombras del mundo), paquetes de texturas (`BindReplacement`), fotos y
  vídeo del modo cinemático. Están en `native/vulkan.cpp` del proyecto original (MostWanted-Android); las opciones
  existen pero en Xbox no hacen todo.
- **Espejo de partidas en USB** (la opción "En la consola y en un USB" del port de 360, que reescribe `partidas.zip`
  tras cada guardado): falta un gancho al cerrar el juego un fichero de partida.
- **My Music** con Media Foundation (en UWP sí hay decodificador de MP3/AAC).
- Ocultar en XBOX OPTIONS las páginas de táctil y teclado, y un icono propio en lugar de Tux.
- Comprobar en la consola que tiene las fuentes japonesa, coreana y china (en el PC están).
- `XLaunchNewImage` (el juego pidiendo otro xbe) termina la app: un paquete no puede lanzar otro exe.
- Visto al probar en el PC (9-12-2026): en una carrera de aceleración en la que se fundió el motor, la repetición no
  dibujaba ningún coche (en las demás carreras sí); en CONTROLES, con una fila de asignación seleccionada, el primer B
  no sale de la sección; la pestaña MY MUSIC del panel F10 aparece aunque My Music no funciona en Xbox; en una
  pantalla de 144 Hz con sincronización vertical va a 53-62 fps: no es el juego, en ese portátil (híbrido Intel +
  GTX 1650) cualquier ventana con Present(1) va a 48 por segundo, también un programa D3D11 vacío y también en la
  Intel; sin sincronización (que en ventana no corta la imagen) el juego va a 130-144.

## Caché de shaders

El backend D3D12 genera el HLSL de cada shader a partir del estado del juego y lo compila con FXC a DXBC. Cada DXBC
nuevo se añade a `LocalState\shadercache\d3d12\shaders.bin`, y al arrancar se cargan todos: FXC solo se llama para
shaders que nunca se habían visto. El log dice cuántos se cargaron (`d3d12: shader cache: ...`).

El DXBC es igual en cualquier GPU, así que la caché del PC serviría en la consola como semilla, pero por ahora
el paquete no lleva ninguna: la consola compila lo suyo la primera vez. Para meter una a mano,
`uwp\package.ps1 -Sign -ShaderSeed <archivo>` (la de este PC está en
`%LOCALAPPDATA%\Packages\MostWantedBE.Xbox_*\LocalState\shadercache\d3d12\shaders.bin`); se lee antes que la caché
propia.

Lo que no se puede precompilar desde el PC es el paso del driver de DXBC al código de la GPU de la consola, que
ocurre al crear cada pipeline (PSO). Ese coste es menor que el de FXC.

Con **sincronización vertical**, la cola de la GPU espera a que DWM devuelva un búfer en un refresco: el juego
espera al fotograma de hace dos (no al anterior) y el backend tiene cuatro en vuelo, o la CPU y la GPU quedaban en
fila (48 fps en una pantalla de 144 Hz, 30 en una de 60 si juntas pasan de 16,7 ms). El archivo `perf` en
`LocalState` activa las líneas `perf:` del log, una por segundo.

Para ese paso está **SHADER PRELOADING** (XBOX OPTIONS > GRÁFICOS, activado por defecto en esta versión): cada
pipeline que se crea queda apuntada en `LocalState\shadercache\d3d12\pipelines.bin` (solo la clave, sin código
del driver), y al arrancar un hilo aparte crea las de partidas anteriores cuyos shaders estén en la caché. El juego
toma las que ya estén hechas y crea él mismo las que aún no; el log dice cuántas se precargaron
(`d3d12: preloaded ...`). No se usa `ID3D12PipelineLibrary`: en la One perdía el dispositivo.

## Agente de UI del port de 360

`.claude/agents/ui-360.md` define el agente **ui-360**: de solo lectura, conoce la UI del port de Xbox 360
(`C:\Users\victor\Documents\proyectos\NFSMW-Recompiled`): el lanzador UWP, sus textos en diez idiomas, la pantalla de
partidas, el menú del juego y los lanzadores de Android y Linux. Pídele pantallas, estilos, cadenas o flujos concretos
para replicarlos aquí; responde con rutas y líneas y lo que no se puede trasladar.

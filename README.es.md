# FC 27 60 fps mod en Switch 2

[English](README.md)

<img src="docs/menu.png" alt="Menú del mod con los ajustes por defecto" width="432">

Mod para [kaiHEN](https://github.com/ouncebrew/kaihen) que sube FC 27 de Switch 2 a 60 fps y permite cambiar la resolución hasta 4K en la tele. Sin el mod, los partidos van a 30 fps y la salida es de 1080p, tanto en dock como en portátil.

- **A 60 fps:** partidos, balón parado y juegos de habilidad.
- **A 30 fps por defecto:** menús, repeticiones y cinemáticas. Se pueden subir a 60 en el menú del mod, pero no se mantienen fijos si no bajas la resolución interna.

## Qué necesitas

- FC 27 para Switch 2, **versión 1.8f** (title ID `0400CE0025D42000`). Con otra versión, el mod no cambia ningún ajuste ni muestra el menú.
- kaiHEN.
- SeedSwap, salvo que instales el mod a mano.

## Instalación

Antes de empezar, haz una copia de tu partida, por ejemplo con [JKSV-NS2](https://github.com/Aster145/JKSV-NS2).

### Con SeedSwap

1. Descarga el zip desde [Releases](../../releases/latest) y descomprímelo en la raíz de la SD. El mod debe quedar en `SD:/switch/seedswap/mods/0400CE0025D42000/FC27-60fps/`.
2. En SeedSwap, abre **Mods** y elige FC 27. Desactiva cualquier otro mod que tenga un archivo `exefs/subsdk9`.
3. Pulsa **A** para activar `FC27-60fps` y **X** para ponerlo en el juego.

Para quitarlo, desactívalo ahí mismo y vuelve a pulsar **X**.

### A mano (sin probar)

Copia el `subsdk9` del zip a `SD:/kaihen/contents/0400CE0025D42000/exefs/subsdk9`. Para quitarlo, borra ese archivo; bórralo también antes de instalar el mod con SeedSwap.

## Menú dentro del juego

Pulsa los dos sticks a la vez para abrirlo. Con la cruceta eliges y cambias los ajustes, y con **B** lo cierras. Los cambios se aplican al momento, pero **no se guardan**: al cerrar el juego vuelven los valores por defecto.

| Ajuste | Qué hace | Por defecto |
|---|---|---|
| Match | Límite de fps del partido: 120, 60, 40 o 30. | 60 fps |
| Menus/replays | Límite de fps de menús, repeticiones y cinemáticas. | 30 fps |
| Screen | Pantalla a 60 o 120 Hz. Los límites de 120 y 40 fps necesitan 120 Hz. | 60 Hz |
| VRR | Permite o apaga el VRR. Solo funciona en portátil. | On |
| TV output | Tamaño de la imagen que sale a la tele: 1080p, 1440p o 4K. En portátil siempre es 1080p. | 1440p |
| Internal res. | Tamaño al que el juego dibuja antes de agrandar la imagen al de salida. `Auto` lo ajusta según la carga. | Auto |
| DLSS | Dibuja más pequeño y reconstruye la imagen hasta el tamaño de salida. Mientras está encendido, decide la resolución interna. | Off |
| DLSS model | `J` y `K` son los modelos más nuevos; `I (light)` es el más ligero. | Default |
| FPS counter | Deja en pantalla los fps y la resolución interna. | Off |

En la tele, los 120 Hz necesitan la opción «Salida de 120 Hz» de la consola y una salida de 1440p como máximo.

### DLSS (experimental)

| Perfil | Salida 1080p | Salida 1440p | Salida 4K |
|---|---|---|---|
| `DLAA` | 1920x1080 | 2560x1440 | 3840x2160 |
| `Quality` | 1517x853 | 2022x1137 | 3033x1706 |
| `Balanced` | 1114x626 | 1485x835 | 2227x1253 |
| `Performance` | 960x540 | 1280x720 | 1920x1080 |
| `Ultra perf.` | 640x360 | 853x480 | 1280x720 |

La tabla muestra a qué tamaño dibuja el juego. DLSS mejora la imagen, pero también consume GPU, sobre todo a 4K: si bajan los fps, elige un perfil o una salida menor.

En mis pruebas mejora levemente la calidad de imagen, pero no es un cambio radical. Si alguien puede hacer más pruebas empíricas y reportarlas, sería genial.

## Rendimiento

- **Dock:** 60 fps a 1080p o 1440p de salida, pero con `Internal res.` en `Auto`.
- **Portátil:** 60 fps con `Internal res.` en `Auto`. También puedes jugar a 1080p con 40 fps, 120 Hz y VRR. Mi sensación es que se ve más nítido, pero menos fluido que a 60.

Para mantener los 60 fps cuando `Internal res.` está en `Auto`, el juego baja la resolución interna en los momentos exigentes.

## Cómo funciona

El mod es un módulo (`subsdk9`) que kaiHEN carga junto al juego. No parchea su código: cambia sus ajustes de fps, resolución y DLSS mientras corre, y dibuja el menú encima de la imagen. Usa unos 41 MB de memoria, casi todos para los modelos de DLSS.

## Créditos

- [SeedSwap](https://github.com/Hinoaaaaaf212/SeedSwap): `tools/module.ld` y `tools/nso_plain.py`.
- [nx2-imgui](https://github.com/capibawa/nx2-imgui), por enseñar cómo dibujar con NVN dentro de un juego.
- [font8x8](https://github.com/dhepper/font8x8), de Daniel Hepper: la letra del menú (dominio público).
- [nxnative](https://github.com/seedds/nxnative), por sus notas sobre los límites de fps de la versión de Switch 1.

## Licencia

[GPL-2.0](LICENSE). Proyecto no oficial, sin relación con EA, Nintendo ni FIFA.

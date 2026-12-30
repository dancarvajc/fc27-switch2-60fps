# FC 27 60 fps mod en Switch 2

[English](README.md)

Mod para [kaiHEN](https://github.com/ouncebrew/kaihen) que desbloquea los fps de FC 27 de Switch 2 a 60 fps.

Mejorado a 60 fps:

- Partidos
- Balón parado
- Juegos de habilidad

No modificado (por ahora):

- Menús y selección de equipación 
- Repeticiones y resúmenes
- Túnel, alineaciones, celebraciones y otras cinemáticas

## Qué necesitas

- FC 27 para Switch 2; title ID `0400CE0025D42000`; **versión 1.8f**.
- kaiHEN.
- SeedSwap, salvo que instales el mod a mano.

Con cualquier otra versión del juego el mod no hace nada. Antes comprueba el identificador del juego
(`59F0C969E2D73B5AFDB899D5D4B7789D490BDD24`).

## Instalación

### Con SeedSwap

1. Haz una copia de tu partida si deseas (**[JKSV-NS2](https://github.com/Aster145/JKSV-NS2)**) de forma preventiva.
2. Descarga `FC27-60fps-0.1.zip` desde [Releases](../../releases/latest). El mod debe quedar en
   `SD:/switch/seedswap/mods/0400CE0025D42000/FC27-60fps/`.
3. En SeedSwap, abre **Mods** y elige FC 27. Pulsa **A** para activar `FC27-60fps` y **X** para ponerlo en el juego.
   Desactiva cualquier otro mod de FC 27 que tenga un archivo `exefs/subsdk9`.

Para quitarlo, desactívalo en el mismo sitio y vuelve a pulsar **X**.

### A mano

También puede funcionar, pero no lo he probado.

1. Haz una copia de tu partida.
2. Copia el `subsdk9` del zip a `SD:/kaihen/contents/0400CE0025D42000/exefs/subsdk9`.
3. Abre el juego.

Para quitarlo, borra ese archivo. Bórralo también antes de instalar el mod con SeedSwap, que no lo sustituye.

## Rendimiento

En las pruebas experimentales, me dio 59,79 fps de media en 50 segundos de juego, pero en general anda 60 fps clavados, ningún problema tuve. El modo portátil lo comprobé al ojo sin medir e igualmente corre a 60 fps. 

La resolución dinámica del juego ahora busca 16 ms por frame en vez de 33 ms, así que la imagen puede verse algo más borrosa en los momentos exigentes.

## Cómo funciona

El mod es un módulo (`subsdk9`) que kaiHEN carga junto al código del juego. Mientras juegas, setea el intervalo de pantalla a 1, el limitador de frames a 60 y el objetivo de tiempo de GPU a 16 ms. 

## Créditos

- [SeedSwap](https://github.com/Hinoaaaaaf212/SeedSwap): `tools/module.ld` y `tools/nso_plain.py`.
- [nxnative](https://github.com/seedds/nxnative), por sus notas sobre los límites de fps de la versión de Switch 1.

## Licencia

[GPL-2.0](LICENSE). Proyecto no oficial, sin relación con EA, Nintendo ni FIFA.

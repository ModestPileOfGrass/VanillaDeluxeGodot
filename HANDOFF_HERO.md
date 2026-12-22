# Handoff para Hero y su agente — Vanilla Deluxe Godot (22 dic 2026)

Port de New Super Mario Bros. DS a Godot 4.7.2, en GDScript. El mundo 1 está encadenado de principio a
fin (menú → intro → mapa → niveles → torre → castillo). Los mundos 2-8 cargan, pero les faltan sprites y
mapa.

- **Rama de trabajo: `avances-limpio`** (PR #1). `main` está parada en el 4 de diciembre.
- No uses `avances-2026-12-07`: es una copia vieja con material del juego y de los mods.
- Este documento sale de leer el código y las notas. Lo que no se ha ejecutado está marcado.

## 1. Los cuatro juegos que necesita el agente

El repositorio solo trae código. Cada persona pone sus propias copias, y **nada de esto se sube**.

| Juego | ¿Obligatorio? | Para qué sirve | Si falta |
|---|---|---|---|
| **New Super Mario Bros. DS** (USA) | Sí | Niveles, enemigos, modelos, música y efectos | No arranca |
| **New Super Mario Bros. Wii** (USA) | Sí, para el juego completo | Menú, HUD, ventanas, brillos del mapa y sonidos | Entra directo al 1-1: **sin menú, mapa ni partidas guardadas** |
| **MMIM** (MiiBumm's Mega Item Mod) | Para Mario y los poderes | Cuerpo y animaciones de Mario y Luigi, trajes, Super Hoja y sonidos | Mario usa el modelo de la DS y no salen los poderes extra |
| **Mario vs Luigi** (MvL) | Junto con MMIM | Hielo, caparazón azul, martillo, hélice, mini y animaciones base | El importador no funciona: pide los dos |

Si dos fuentes chocan: **MMIM manda en animaciones y sonidos de poderes; la ROM de DS manda en niveles,
física y enemigos.** La flor de hielo usa la textura de MvL, porque MMIM no la tiene.

### 1.1 New Super Mario Bros. DS

- Versión de EE. UU., código `A2DE`. Con otra región el juego la rechaza.
- SHA-1 esperado: `a22713711b5cd58dfbafc9688dadea66c59888ce`. Si no coincide, avisa pero deja seguir.
- **Para jugar:** se elige el `.nds` al arrancar o se arrastra a la ventana. Queda guardado en `user://`.
- **Para las pruebas:** variable `FIXTURE` con la ruta del `.nds`.
- Usa las carpetas `/course`, `/enemy`, `/player`, `/map`, `/obj`, `/uiStudio`, `/polygon_unit`,
  `/particle`, `/script`, `/BG_*` y `sound_data.sdat`. No hay que extraer nada a mano.
- Para mirar dentro: `python3 tools/rom.py ls <texto>` y `python3 tools/rom.py names <archivo>`.
- Código: `rom_store.gd`, `nds_rom.gd`, `nitro_model.gd`, `nds_sound.gd` (en `scripts/port/`).

### 1.2 New Super Mario Bros. Wii

Hace falta la carpeta `DATA/files` del juego de EE. UU. extraída con Dolphin (clic derecho en el juego →
Propiedades → Sistema de archivos → extraer). El código solo lee estos ocho archivos:

```
Layout/gameScene/gameScene.arc                 HUD, iconos y monedas (con este detecta si hay Wii)
Layout/stockItem/stockItem.arc                 recuadro de reserva e iconos de objetos
Layout/yesnoWindow/yesnoWindow.arc             ventana Sí/No del mapa
US/EngUS/Font/mj2d01_marioFont_64_IA4.brfnt    letras y números del HUD y del menú
US/EngUS/Font/mj2d00_MessageFont_32_I4.brfnt   texto de las ventanas
US/EngUS/Font/mj2d00_PictureFont_32_RGBA8.brfnt  dibujos de botones
Effect/effect_wnmario_map.breft                brillo, humo y aro del mapa
Sound/wii_mj2d_sound.brsar                     efectos de sonido
```

Se busca en este orden:
1. Variable `WII_DIR`, con la ruta de `DATA/files`.
2. Archivo `user://wii_dir.txt`, con esa ruta en una línea.
3. Carpeta `wii_files/` en la raíz del proyecto, con las mismas subcarpetas (Git la ignora).

F6 cambia entre sonidos de Wii y de DS. Código: `wii_assets.gd`, `wii_sound.gd`, `wide_hud.gd` y `menu/`.

### 1.3 MMIM

- Descarga del autor: https://miibumm.itch.io/mmim (versión de Windows, Win64).
- Las notas **no dicen con qué versión** se hizo el trabajo; en la web figura la 1.0.0.0. Pregúntale al
  dueño del repositorio si algo no cuadra.
- Descomprime y apunta a la carpeta que contiene `*_Data`, con archivos `.assets` dentro.
- De aquí salen: cuerpo grande y pequeño, 10 trajes, tanuki con cola animada, pingüino, Luigi y su traje
  de zorro, los objetos de cada poder, el controlador de animaciones (68 estados) y los sonidos.

### 1.4 Mario vs Luigi

- Descarga del autor: https://github.com/ipodtouch0218/NSMB-MarioVsLuigi/releases
- Los valores del proyecto se sacaron de la **v2.2.0.1**. Usa esa: otra versión puede cambiar nombres.
- Descomprime la versión de Windows y apunta a la carpeta que contiene `*_Data/data.unity3d`.
- De aquí salen: flor y bolas de hielo, bloque de hielo, caparazón azul, martillo, hélice, mini, iconos
  de reserva, animaciones base y texturas de Luigi.

### 1.5 Convertir MMIM y MvL en `mod_assets`

```
pip install UnityPy numpy pillow
python3 tools/import_mod_assets.py "<carpeta de MvL>" "<carpeta de MMIM>" mod_assets
```

**Primero MvL y después MMIM.** Para comprobar que salió bien:

- Deben existir `ice_flower.png` (con él detecta los mods), `mvl_mario.json`, `mvl_animator.json`,
  `mmim_animator.json`, `mmim_large.json`, `mmim_small.json`, `tanooki.json`, `tail.json`, `sfx/` y `luigi/`.
- En la salida no debe aparecer «ERROR: no se pudo leer el Animator de MvL», «sin animaciones de MMIM» ni
  «sin sonidos». El importador sigue aunque algo falle, así que hay que leerla.
- `python3 tools/catalogo/catalogo.py mod_assets data/catalogo.json --check` revisa que no falte nada.
- Lo de Luigi queda anotado en `mod_assets/luigi_log.txt`.

En Linux los sonidos pueden necesitar `libvorbis` y `libvorbisenc`. En Windows usa lo que trae UnityPy.

Se busca en `MOD_ASSETS`; si no, en `user://mod_assets` o en `mod_assets/` del proyecto. Entre esas dos
gana la más reciente, así que borra las copias viejas.

`GENERAR.bat` y `TANDA_PC.md` se mencionan en el código y en las notas, pero **no están en el repositorio**.
El comando de arriba reemplaza a `GENERAR.bat`.

Para consultar valores internos de los mods (velocidades, gravedad):
`python3 tools/dump_mod_data.py <MvL> <MMIM> <salida>`. La salida tampoco se sube.

## 2. Primera sesión del agente

```
git clone -b avances-limpio https://github.com/seiiimy/VanillaDeluxeGodot
cd VanillaDeluxeGodot
```

Las rutas por defecto de los scripts son de otra máquina: define siempre las variables.

```
# Linux, WSL o Git Bash
export GODOT="/ruta/Godot_v4.7.2"  FIXTURE="/ruta/nsmb.nds"
export MOD_ASSETS="/ruta/mod_assets"  WII_DIR="/ruta/DATA/files"

# PowerShell, para jugar
$env:WII_DIR="C:\ruta\DATA\files"; $env:MOD_ASSETS="C:\ruta\mod_assets"; & "C:\ruta\Godot.exe" --path .
```

Las pruebas son de bash; en Windows no se han comprobado. `user://` en Windows es
`%APPDATA%\Godot\app_userdata\Vanilla Deluxe Godot Port\`.

1. `"$GODOT" --headless --editor --quit --path .` una vez, para crear la caché.
2. `tools/regresion.sh` → debe dar 14/14 (Mario y poderes).
3. `tools/finales.sh` → debe dar 9/9 (cada nivel del mundo 1 termina).
4. `python3 tools/inventory.py "$FIXTURE"` → crea `generated/` con la cola de prioridades.
5. Solo entonces empezar por la sección 4.

**Controles:** A/D o flechas mover · Espacio o Z saltar · **Shift o X correr y usar el poder** · S o ↓
agacharse · Q soltar la reserva · E elegir objeto de reserva (para probar poderes) · Esc o Enter pausa.
**Desarrollo:** F1 niveles · F2 reiniciar · F3 datos · F4 colisiones · F6 sonidos Wii/DS · Tab vista
ancha/DS.

## 3. Qué se ha comprobado

- **Hoy**, en un clon limpio con Godot 4.7.2 en Linux y sin ninguno de los cuatro juegos: importa sin
  errores, cargan los 173 scripts y escenas, y arranca.
- **Hoy no** se ha jugado, ni ejecutado el importador, ni repetido pruebas. El 14/14 y el 9/9 son
  resultados anotados entre el 7 y el 11 de diciembre.

## 4. Por arreglar

### Primero
1. **El juego exportado sale sin `data/`** (comprobado hoy). `export_presets.cfg` excluye `data/*`, y ahí está
   `actor_registry.json`: sin él no salen los enemigos ni objetos del registro. Quitar `data/*, ` de los dos
   `exclude_filter` lo arregla (también comprobado).
2. **No hay exportación para Windows**, solo Web y Linux. Al crearla, no excluir `data/*`. Un juego
   exportado debe encontrar los mods en `user://mod_assets` y el Wii con `user://wii_dir.txt`: falta probarlo.
3. **Torre (A07), vista ancha:** franja gris en el borde izquierdo; el fondo no llega.
4. **1-1, meta:** textura con fallo justo después del banderín. Se ve con `autoplay`, LEVEL=A01, hacia el
   fotograma 1516.
5. **1-A (A06_2), vista ancha:** banda rara de agua abajo (sprites 316 y 317).
6. **Título:** el logo sale cortado arriba el primer segundo. Mirar antes si el original también lo hace.

### Juego de DS
7. No se leen las animaciones de textura `.nsbta` (llamarada de Bowser, `koopafire1`).
8. Escenas del castillo: Bowser Jr. antes del combate y Bowser esqueleto al final.
9. Intro: rayo, nube, humo, pájaros, toads y polvo.
10. Bowser se adelanta ~1 fotograma al encadenar dos `kp_walk`.
11. Anillo rojo (34): faltan su sonido y el premio por las 8 monedas.
12. Agua y lava no suben ni bajan.
13. Megachampiñón: extremos del medidor sin dibujar y ritmo de llenado sin medir; la caída sobre bloques
    difiere un poco del original.
14. `pruebas_melonds/verify_all.sh` no funciona tal cual: usa rutas de `/home/claude/test` y trazas que no se
    suben. Hay que volver a grabarlas con melonDS.

### MMIM y Mario vs Luigi
15. **La física de hielo, caparazón, martillo, hélice y mini es la de MvL.** Falta ajustarla a MMIM.
16. **Traje de pingüino:** hay modelo importado y código para deslizarse, pero nada lo activa. Falta el objeto,
    el modelo en el juego y sus sonidos.
17. **Otros poderes de MMIM** (nube, oro, rayo, súper martillo, bumerán, abeja): se importan texturas,
    piezas o sonidos, pero no hay poder jugable.
18. **Partidas de Mario vs. Luigi:** existe la pantalla de selección; al empezar dice «coming soon».
    No hay modo de juego ni online.
19. Partículas al romperse el hielo.

### Wii
20. Marcador del mapa con los diseños del Wii: `corseSelectMenu`, `corseSelectUIGuide` y
    `worldCollectionCoin` (carpeta `Layout/`). Estaba planeado y ningún código los lee todavía.
21. Sin los archivos del Wii no hay menú ni mapa. Decidir si se hace una versión con gráficos de DS.

### Mundos 2-8
22. Sprites sin hacer: Swooper (222), Bob-omb (28), bloque ? con alas (290), niebla (310).
23. A medias: Hammer Bro. (59) no lanza martillos; Boomerang Bro. (158) no lanza el bumerán; Venus Fire Trap
    (123) no escupe fuego.
24. Interruptores ?/!, ascensores giratorios, eventos y el resto: `python3 tools/mundo.py N` los lista por
    niveles que desbloquean. Lo aproximado está en `note`, en `data/actor_registry.json`.
25. Mapas de los mundos 2-8. `world_map.gd` se puede reutilizar.
26. Minijuegos: solo la entrada del menú.

## 5. Por probar

- [ ] Importador con MMIM y MvL en Windows, de principio a fin.
- [ ] Windows: abrir, elegir ROM, jugar, cerrar y volver a entrar.
- [ ] `regresion.sh` y `finales.sh` antes de tocar nada, como punto de partida.
- [ ] Mundo 1 entero a mano, sin selector ni invencibilidad, con Mario y con Luigi.
- [ ] Puntos 3 a 6 de la sección 4: confirmar que se ven en tu PC.
- [ ] Guardar, cargar, exportar e importar partida, `.sav` de DS, morir y volver al mapa, Game Over.
- [ ] Salidas secretas, casas Toad y Monedas Estrella.
- [ ] Poderes con los dos personajes: fuego, hielo, hoja, caparazón, martillo, hélice, mini y mega.
      Mirar modelo, animación y sonido, y que se conserven al pasar de nivel.
- [ ] Solo con la ROM, y con la ROM más cada una de las otras fuentes: que no falle.
- [ ] Vista ancha y modo DS (Tab) en cada nivel del mundo 1.
- [ ] Todas las opciones del menú, mando y reasignar botones.
- [ ] Rendimiento con gráfica real: solo está medida la CPU (0,5–1,1 ms por fotograma).
- [ ] Goombas y Koopas en cuestas de A04_1 y sus caídas en A02_1 y A02_3. El saltito en cuestas se corrigió
      el 9 de diciembre, aunque otras notas aún lo dan por pendiente.
- [ ] El juego exportado, después de los puntos 1 y 2.

## 6. Reglas para el agente

- **Nada de los cuatro juegos al repositorio**, que es público: ni ROM, `mod_assets/`, `wii_files/`,
  `generated/`, capturas ni trazas de memoria. Revisar `git status` antes de cada commit.
- No dibujar ni inventar recursos: solo los de las cuatro fuentes.
- No programar niveles a mano: todos salen de la ROM con el mismo cargador.
- Un sprite desconocido se marca, no se sustituye por otro.
- Antes de decir «igual que el original», medirlo en melonDS (`GUIA_RAPIDA.md` y `tools/emu/harness/README.md`).
- Antes de cerrar un cambio: `regresion.sh` 14/14 y `finales.sh` 9/9.
- Commits pequeños, en una rama propia y con PR hacia `avances-limpio`.

## 7. Qué leer después

1. `CLAUDE.md`: reglas cortas del proyecto.
2. `GUIA_RAPIDA.md`: cómo añadir sprites y comparar con el original.
3. `PROGRESS.md`: la primera sección es la vigente. Desde «Estado actual (2026-12-01)» es viejo.
4. `INDICE.md`: archivo y línea de cada función.
5. `legado/docs/PORT_1-1.md`: medidas del 1-1 y detalle de cómo se integraron MvL y MMIM. Es lo único de
   `legado/` que sigue siendo útil.

## 8. Mensaje para pegarle al agente

> Trabaja en VanillaDeluxeGodot, rama `avances-limpio`. Lee `HANDOFF_HERO.md` entero, `CLAUDE.md` y
> `GUIA_RAPIDA.md`. Antes de tocar código, comprueba que tienes mis cuatro fuentes: ROM de NSMB DS USA
> (`FIXTURE`), `DATA/files` de NSMB Wii (`WII_DIR`) y `mod_assets` generado de Mario vs Luigi y MMIM
> (`MOD_ASSETS`). Si falta alguna, dime cuál. Ejecuta `tools/regresion.sh` y `tools/finales.sh` y enséñame
> el resultado. Después empieza por los puntos 1 y 2 de «Por arreglar», en una rama nueva. No subas nada
> extraído de los juegos.

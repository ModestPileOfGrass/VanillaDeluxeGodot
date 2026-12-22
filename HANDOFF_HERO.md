# Handoff para Hero — Vanilla Deluxe Godot (22 dic 2026)

Port de New Super Mario Bros. DS a Godot 4.7.2. El mundo 1 se juega entero (menú → intro → mapa →
niveles → torre → castillo). Los mundos 2-8 cargan, pero les faltan sprites y no tienen mapa.

**Trabaja en la rama `avances-limpio`** (PR #1). `main` está parada en el 4 de diciembre.
No uses `avances-2026-12-07`: es una copia vieja con material del juego y de los mods.

## 1. Arrancar

```
git clone -b avances-limpio https://github.com/seiiimy/VanillaDeluxeGodot
```

1. Abre `project.godot` con Godot **4.7.2** (no hace falta compilar nada).
2. Ejecuta. La primera vez pide tu ROM de NSMB (USA) `.nds`; después entra directo al juego.
3. Controles: A/D o flechas, Espacio salta, J poder, K cola. F1 niveles, F2 reinicia, F3 datos de
   desarrollo, F4 colisiones, Tab cambia entre vista ancha y pantallas de DS.

### Lo que no está en el repositorio (cada uno pone su copia)

| Qué | Para qué | Dónde |
|---|---|---|
| ROM NSMB DS (USA) | Obligatorio | Se elige al arrancar, o variable `FIXTURE` |
| Mario vs Luigi + MMIM | Modelos, animaciones y poderes extra | `mod_assets/` o variable `MOD_ASSETS` |
| Archivos de NSMB Wii (`DATA/files`) | HUD, ventanas y sonidos del Wii | Variable `WII_DIR` |

Los mods se importan con `python3 tools/import_mod_assets.py <carpeta MvL> <carpeta MMIM> mod_assets`
(necesita `pip install UnityPy numpy scipy pillow`).

### Pruebas automáticas

Son scripts de bash: en Windows, Git Bash o WSL (sin comprobar en Windows). Sus rutas por defecto son
de otra máquina, así que define siempre las variables:

```
export GODOT=/ruta/Godot_v4.7.2   FIXTURE=/ruta/nsmb.nds
export MOD_ASSETS=/ruta/mod_assets   WII_DIR=/ruta/DATA/files
tools/regresion.sh     # Mario y poderes: debe dar 14/14
tools/finales.sh       # cada nivel del mundo 1 termina: debe dar 9/9
tools/niveles.sh 2     # errores por nivel de un mundo
python3 tools/mundo.py 2   # sprites que faltan en un mundo
```

## 2. Qué se ha comprobado

Hoy, en un clon limpio con Godot 4.7.2 en Linux y **sin ROM**: el proyecto importa sin errores, cargan
los 173 scripts y escenas, arranca, y los JSON, Python y bash no tienen errores de sintaxis.

**No se ha jugado ni se han repetido las pruebas con ROM.** El 14/14 y el 9/9 son los resultados
anotados en las sesiones del 7 al 11 de diciembre.

## 3. Por arreglar

Primero:

1. **El juego exportado sale sin `data/`** (comprobado hoy). `export_presets.cfg` excluye `data/*`, y ahí
   está `actor_registry.json`: sin él no se crea ningún enemigo ni objeto del registro. Quitar `data/*, `
   de los dos `exclude_filter`; con ese cambio los 5 JSON entran en el paquete (también comprobado).
2. **No hay preset de exportación para Windows**, solo Web y Linux. Crearlo en Proyecto → Exportar, sin
   excluir `data/*`.
3. **Torre (A07), vista ancha**: franja gris en el borde izquierdo.
4. **1-1, meta**: textura con fallo justo después de agarrar el banderín.
5. **1-A (A06_2), vista ancha**: banda rara de agua abajo (sprites 316/317).
6. **Título**: el logo sale cortado arriba el primer segundo. Mirar antes si el original también lo hace.

Después:

7. No se leen las animaciones de textura `.nsbta` (llamarada de Bowser, `koopafire1`).
8. Faltan las escenas del castillo: Bowser Jr. antes del combate y Bowser esqueleto al final.
9. Efectos de la intro: rayo, nube, humo, pájaros, toads y polvo.
10. Bowser se adelanta ~1 fotograma al encadenar dos `kp_walk`.
11. `pruebas_melonds/verify_all.sh` (1-1 contra el original) no funciona tal cual: usa rutas de
    `/home/claude/test` y trazas grandes que no se suben. Hay que volver a grabarlas con melonDS.

### Sprites

- Sin hacer: Swooper (222), Bob-omb (28), bloque ? con alas (290), niebla (310).
- A medias: Hammer Bro. (59) no lanza martillos; Boomerang Bro. (158) no lanza el bumerán; Venus Fire
  Trap (123) no escupe fuego.
- El resto de los mundos 2-8: `python3 tools/mundo.py N` los lista por niveles que desbloquean.
- Lo aproximado está en el campo `note` de cada sprite en `data/actor_registry.json`.

### Falta por construir

- Mapas de los mundos 2-8 (el código de `world_map.gd` se puede reutilizar).
- Partidas de Mario vs. Luigi (hoy solo está el menú) y minijuegos.

## 4. Por probar

- [ ] En Windows: abrir, elegir ROM, jugar, cerrar y volver a entrar.
- [ ] `regresion.sh` y `finales.sh` con tu ROM, antes de tocar nada, para tener tu punto de partida.
- [ ] Mundo 1 entero a mano, sin invencibilidad ni selector, con Mario y con Luigi.
- [ ] Los puntos 3 a 6 de arriba: confirmar que se ven en tu PC.
- [ ] Guardar y cargar, morir y volver al mapa, Game Over, importar un `.sav` de DS.
- [ ] Salidas secretas, casas Toad (la azul y otras tienen partes aproximadas) y Monedas Estrella.
- [ ] Todos los poderes: fuego, hielo, hoja, caparazón, martillo, hélice, mini, mega.
- [ ] Jugar sin `MOD_ASSETS` y sin `WII_DIR`: debe usar los gráficos y sonidos de la DS.
- [ ] Vista ancha y modo DS (Tab) en cada nivel del mundo 1.
- [ ] Rendimiento con gráfica real: solo está medida la CPU (0,5–1,1 ms por fotograma).
- [ ] Goombas y Koopas en cuestas de A04_1, y sus caídas en A02_1 y A02_3. El saltito en cuestas se
      corrigió el 9 de diciembre, aunque `PROGRESS.md` y `GUIA_RAPIDA.md` aún lo dan por pendiente.
- [ ] El juego exportado, después de arreglar los puntos 1 y 2.

## 5. Reglas

- **Nada del juego ni de los mods al repositorio**: ni ROM, ni `mod_assets/`, ni capturas, ni trazas de
  memoria. Es público. Revisa `git status` antes de cada commit.
- No programar niveles a mano: todos salen de la ROM con el mismo cargador.
- Medir en melonDS antes de dar algo por igual al original.
- Commits pequeños en una rama propia y PR hacia `avances-limpio`.

## 6. Qué leer

1. `GUIA_RAPIDA.md`: cómo añadir sprites y comparar con el original.
2. `PROGRESS.md`: la primera sección es la vigente; de «Estado actual (2026-12-01)» en adelante es viejo.
3. `INDICE.md`: en qué archivo y línea está cada función.
4. `CLAUDE.md`: reglas, si usas Claude Code.

`legado/` es el prototipo anterior: no se usa.

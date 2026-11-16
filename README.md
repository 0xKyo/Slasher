# Slasher

Hack and slash en 45° (estilo Hades), Unreal Engine 5.8. Un prototipo de una sala: 3 waves + boss.

## Estructura

```
Source/Slasher/        C++ del juego (un solo módulo)
  Core/                Módulo, GameInstance, GameMode, PlayerController
  Characters/          CharacterBase, Hero, Enemy, DamageNumber
  World/               Room (sala: puerta, música, waves)
  Settings/            VisualSettings (viñeta, sangre, dificultad)
  UI/                  Widgets UMG (HUD, menú, pausa, opciones, créditos, fin) + helpers SlasherUI
Content/
  Blueprints/          BP_ de cada clase C++ (generados por script)
  Levels/              Mapas (generados por script)
  Materials/ Terrain/ UI/ Audio/   Assets propios (Audio = copias normalizadas)
  External/            Packs de terceros: NO se tocan (duplicar a carpeta propia para editar)
Tools/
  build/               build_blueprints.py, build_levels.py, terrain_lib.py (generan BPs y niveles)
  audio/               export -> measure -> audio_gains.json -> audio_norm.py; sonido de click
  dev/                 scripts de prueba/ajuste (set_sword, test_terrain)
  logs/                salida de los scripts
Config/                .ini del proyecto
```

Los `#include` siguen siendo por nombre (`#include "SlasherHero.h"`): `Slasher.Build.cs` agrega las subcarpetas al include path.

## Flujos habituales

Motor: `E:\Apps\UE_5.8`. Desde la raíz del proyecto (PowerShell):

- **Compilar:** `Build.bat SlasherEditor Win64 Development -Project=<ruta>\Slasher.uproject`
- **Regenerar archivos de VS** (tras agregar/mover .cpp/.h): `Build.bat -ProjectFiles -Project=<ruta>\Slasher.uproject -Game -Engine`
- **Regenerar Blueprints:** `UnrealEditor-Cmd.exe Slasher.uproject -ExecutePythonScript=Tools/build/build_blueprints.py -unattended -nosplash -nullrhi`
- **Regenerar niveles:** borrar `Content/Levels/*.umap` y correr `Tools/build/build_levels.py` igual que arriba.
- **Audio:** `Tools/audio/export_audio.py` (editor) -> `python Tools/audio/measure_audio.py` -> los build leen `audio_gains.json`.

Los cambios de arte/gameplay se hacen editando los scripts y regenerando, no a mano en el editor.

## Carpetas generadas (ignorables)

`Binaries/ Intermediate/ DerivedDataCache/ Saved/ Packaged*/ Build/ .vs/`

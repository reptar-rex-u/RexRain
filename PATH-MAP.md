# RexRain Path Map

## Identity

- Root: `R:\RexApps\5. Windows Apps\RexRain`
- Binary: `dist\RexRain.exe`
- Version: 1.1.0 (2026-12-25)
- Stack: C++ / Win32 / Direct2D
- License: GPL-3.0 fork of RainProject (Let It Rain v2.2.1)

## Connections

- Fabric brief: [RexRain - Brief](fabric://fabric.so/home?expandedFdocId=dd9425e7-4cc9-4851-90d8-11807c00e5d7) (pointer: `.cursor/fabric-brief.json`)
- RexControls AMBIENT lifecycle: Start, Stop, Configure, AUTO-START
- RexControls settings: `%APPDATA%\RexControls\settings.ini` section `[Ambient]`
- RexRain settings: `%APPDATA%\RexRain\settings.ini`
- Build: `Src\buildall.ps1` (VS 2022 MSBuild, x64 Release → `dist\`)
- CLI: `--stop`, `--configure`, `--rain`, `--snow`, `--scene NAME`, `--intensity N`
- FollowWeather HTTPS: `ipapi.co`, `ipinfo.io`, `api.open-meteo.com`

RexRain is excluded from RexControls Start All / Stop All. No system tray icon.

## Settings keys (1.1.0)

`SceneType`, `Opacity`, `FallSpeed`, `ParticleSize`, `PauseWhenIdle`,
`PauseWhenFullscreen`, `WindowSplash`, `AudioReactive`, `MeltSnow`,
`EnabledMonitors`, `MonitorScenes`, plus existing `MaxParticles`, `WindSpeed`,
`ParticleColor`, `AllowHide`, `SimpleSnowHeap`, and legacy `ParticleType`.

## Scenes

Rain, Snow, Drizzle, Storm, Sleet, Hail, Fog, Wind, Thunderstorm, Rainbow, Leaves,
Blossoms, Fireflies, Pollen, Butterflies, Aurora, Stars, FirefliesRain, Bokeh,
FilmGrain, Matrix, Ink, Constellations, LavaLamp, Confetti, AutoTime, AutoSeason,
Holiday, FollowWeather.

## Change checklists

### When RexControls ambient wiring changes

1. RexControls `PATH-MAP.md` and `settings.ini` `[Ambient]` docs.
2. This PATH-MAP and README.

### When the project root moves

1. This PATH-MAP
2. `C:\Users\Rex\.cursor\path-registry.md` (master) and `R:\RexApps\.cursor\path-registry.md`

### When FollowWeather endpoints change

1. This PATH-MAP
2. README scene notes

# RexRain

RexRain 1.1.0 is a RexControls-managed ambient overlay for Windows. It is a
GPL-3.0 fork of [riyasy/RainProject](https://github.com/riyasy/RainProject) (Let It Rain
v2.2.1 baseline), rebranded for the Rex stack with no system tray icon.

Lifecycle is controlled from RexControls. RexRain exposes a small CLI instead of a
notification-area menu.

## Scenes

Besides rain and snow, the overlay can run these named scenes:

Drizzle, Storm, Sleet, Hail, Fog, Wind, Thunderstorm, Rainbow, Leaves, Blossoms,
Fireflies, Pollen, Butterflies, Aurora, Stars, FirefliesRain, Bokeh, FilmGrain,
Matrix, Ink, Constellations, LavaLamp, Confetti, AutoTime, AutoSeason, Holiday,
FollowWeather.

`AutoTime`, `AutoSeason`, and `Holiday` pick a scene from the local clock.
`FollowWeather` fetches current conditions (Open-Meteo, with IP geolocation) and
maps them onto a scene.

## Build

Requirements:

- Visual Studio 2022 with the Desktop development with C++ workload
- Windows 10/11 SDK

From `Src`:

```powershell
.\buildall.ps1
```

Release output:

`R:\RexApps\5. Windows Apps\RexRain\dist\RexRain.exe`

## CLI

| Argument | Behavior |
|---|---|
| *(none)* | Start the overlay if another instance is not already running |
| `--stop` | Gracefully close the running instance |
| `--configure` | Show the native settings dialog on the running instance, or start and open it |
| `--rain` | Set the scene to Rain (writes settings; reloads a running instance) |
| `--snow` | Set the scene to Snow (writes settings; reloads a running instance) |
| `--scene NAME` | Set the scene by name (also `--scene=NAME`). Unknown names fall back to Rain |
| `--intensity N` | Set particle intensity (`MaxParticles`, clamped 5–50; also `--intensity=N`) |

Scene names match the list above (`Rain`, `Snow`, `FirefliesRain`, and so on).

## Settings

`%APPDATA%\RexRain\settings.ini`

Existing keys still apply (`MaxParticles`, `WindSpeed`, `ParticleColor`, `AllowHide`,
`SimpleSnowHeap`, plus legacy `ParticleType`). Version 1.1.0 adds:

| Key | Role |
|---|---|
| `SceneType` | Integer scene id (0 = Rain, 1 = Snow, …). Replaces rain/snow-only selection |
| `Opacity` | Overlay opacity, 10–100 |
| `FallSpeed` | Particle fall speed, 10–100 |
| `ParticleSize` | Particle size, 10–100 |
| `PauseWhenIdle` | Pause animation when the user is idle |
| `PauseWhenFullscreen` | Pause when a fullscreen window covers the monitor |
| `WindowSplash` | Splash particles on window ledges |
| `AudioReactive` | Scale density and opacity from system audio |
| `MeltSnow` | Melt accumulated snow over time |
| `EnabledMonitors` | Empty = all displays; otherwise comma-separated monitor names |
| `MonitorScenes` | Optional `MonitorName=SceneName` pairs, comma-separated |

Windows startup is owned by RexControls (`[Ambient] RexRain` in the RexControls settings file), not RexRain itself.

Fabric brief: [RexRain - Brief](fabric://fabric.so/home?expandedFdocId=dd9425e7-4cc9-4851-90d8-11807c00e5d7) (pointer: `.cursor/fabric-brief.json`)

## Cursor subagents

| Agent | Use for |
|---|---|
| `rexrain-cpp` | Direct2D rendering, weather fetch, Win32 lifecycle |
| `rexrain-scenes` | Ambient scene behavior |
| `rexrain-docs` | README, CHANGELOG, PATH-MAP |

## Attribution

See `NOTICE` and upstream `LICENSE`. RexRain is derived from RainProject and remains
GPL-3.0. This fork must not use the Let It Rain name or logo.

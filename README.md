# RexRain

RexRain 1.3.0 is an ambient overlay for Windows. It is a GPL-3.0 fork of
[riyasy/RainProject](https://github.com/riyasy/RainProject) (Let It Rain v2.2.1 baseline),
rebranded for the Rex stack.

While the overlay is running, RexRain shows a notification-area tray icon.
Right-click the tray icon for **Configure** and **Exit**. Double-click the tray
icon to open Configure.

Tray **Configure** / **Exit** is how a standalone RexApps install is configured.
RexControls Start, Stop, Configure, and AUTO-START still work.

## Scenes

Choose a scene in Configure. Rain effects are grouped by intensity.

Drizzle, Rainbow, Rain, Sleet, Hail, Storm, Thunderstorm, Snow, Fog, Wind,
Leaves, Blossoms, Fireflies, Butterflies, Aurora, Stars, Bokeh, FilmGrain,
Matrix, Ink, Constellations, LavaLamp, Confetti, AutoTime, AutoSeason, Holiday,
FollowWeather.

`AutoTime`, `AutoSeason`, and `Holiday` pick a scene from the local clock.
`FollowWeather` fetches current conditions (Open-Meteo, with IP geolocation) and
maps them onto a scene.

## Build

Requirements:

- Visual Studio Build Tools with the v145 C++ toolset
- Windows 10/11 SDK

From `Src`:

```powershell
.\buildall.ps1
```

Release output:

`dist\RexRain.exe`

## Publish

From the project root:

```powershell
.\publish.ps1
```

`publish.ps1` builds `dist\RexRain.exe` and uploads `RexRain-1.3.0.zip` to GitHub
[reptar-rex-u/RexRain](https://github.com/reptar-rex-u/RexRain). RexApps reads
those releases when installing RexRain.

## Tray

| Action | Behavior |
|---|---|
| Right-click the tray icon | Open the menu with Configure and Exit |
| Double-click the tray icon | Open Configure |
| Configure | Show the native settings dialog |
| Exit | Close the running overlay |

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

Older selections of Pollen and FirefliesRain now open Bokeh and Fireflies respectively.

## Settings

`%APPDATA%\RexRain\settings.ini`

In Constellations, adjust the five star colors in Configure. The percentages
balance automatically. Reset mix restores 50% primary, 15% violet, 15% gold,
10% blue and 10% rose. The mix is saved under `[Constellations]`.

First-run defaults are listed below.

| Key | Default |
|---|---|
| `SceneType` | Constellations (`22`) |
| `MaxParticles` | `40` |
| `WindSpeed` | `1` |
| `ParticleColor` | `00FCFAB8` |
| `Opacity` | `70` |
| `FallSpeed` | `60` |
| `ParticleSize` | `49` |
| `PauseWhenIdle` | on |

Existing `%APPDATA%\RexRain\settings.ini` files are left alone. A PC that already
ran 1.1.0 keeps its saved scene until Configure is used, or until `settings.ini`
is deleted so the new defaults apply.

Existing keys still apply (`MaxParticles`, `WindSpeed`, `ParticleColor`, `AllowHide`,
`SimpleSnowHeap`, plus legacy `ParticleType`). Version 1.1.0 added:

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

Windows startup for RexControls-managed installs is owned by RexControls
(`[Ambient] RexRain` in the RexControls settings file). Tray Configure / Exit is
how a standalone RexApps install is configured.

## Attribution

See `NOTICE` and upstream `LICENSE`. RexRain is derived from RainProject and remains
GPL-3.0. This fork must not use the Let It Rain name or logo.

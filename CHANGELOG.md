# Changelog

## [1.3.0] - 2026-12-29

- Redesigned Configure with a larger, open layout, scalable controls and keyboard navigation.
- Added five automatically balanced star colors, softer links and solo star twinkles.
- Kept window splashes on foreground rain. Distant drops continue down the display.
- Reworked snowfall, settling and melting, rainbow optics, ink diffusion and lava contours.
- Refined movement, lighting and variation across the remaining scenes.
- Retired Pollen and FirefliesRain. Their saved IDs now select Bokeh and Fireflies.

## [1.2.0] - 2026-12-27

- Added a notification-area tray icon while the overlay is running.
- Right-click the tray icon for Configure and Exit.
- Double-click the tray icon to open Configure.
- Tray Configure / Exit is how a standalone RexApps install is configured.
- RexControls Start, Stop, Configure, and AUTO-START still work.
- First-run defaults now match the overlay look used with RexControls on the main
  PC: `SceneType` Constellations (`22`), `MaxParticles` `40`, `WindSpeed` `1`,
  `ParticleColor` `00FCFAB8`, `Opacity` `70`, `FallSpeed` `60`, `ParticleSize` `49`,
  `PauseWhenIdle` on.
- Existing `%APPDATA%\RexRain\settings.ini` files are left alone. A PC that already
  ran 1.1.0 keeps its saved scene until Configure is used, or until `settings.ini`
  is deleted so the new defaults apply.
- CLI unchanged: `--stop`, `--configure`, `--rain`, `--snow`, `--scene NAME`, `--intensity N`.
- Publish with `.\publish.ps1`, which builds `dist\RexRain.exe` and uploads
  `RexRain-1.2.0.zip` to GitHub `reptar-rex-u/RexRain`.
- Settings still `%APPDATA%\RexRain\settings.ini`.
- Same ambient scenes as 1.1.0.

## [1.1.0] - 2026-12-25

- Expanded the overlay from rain/snow to named ambient scenes: Drizzle, Storm, Sleet,
  Hail, Fog, Wind, Thunderstorm, Rainbow, Leaves, Blossoms, Fireflies, Pollen,
  Butterflies, Aurora, Stars, FirefliesRain, Bokeh, FilmGrain, Matrix, Ink,
  Constellations, LavaLamp, Confetti, AutoTime, AutoSeason, Holiday, FollowWeather.
- Added CLI flags `--rain`, `--snow`, `--scene NAME`, and `--intensity N` alongside
  `--stop` and `--configure`.
- Added settings keys `SceneType`, `Opacity`, `FallSpeed`, `ParticleSize`,
  `PauseWhenIdle`, `PauseWhenFullscreen`, `WindowSplash`, `AudioReactive`, `MeltSnow`,
  `EnabledMonitors`, and `MonitorScenes` in `%APPDATA%\RexRain\settings.ini`.
- `FollowWeather` uses IP geolocation and Open-Meteo current conditions.
- Build path unchanged: `Src\buildall.ps1` → `dist\RexRain.exe`.

## [Unreleased] — 2026-11-25 docs sync

- Local README, PATH-MAP, CHANGELOG, and `.cursor/fabric-brief.json` pointer alignment (Fabric brief unchanged in-repo).


## [1.0.0] - 2026-08-27

- Initial RexRain fork from RainProject v2.2.1 for RexControls integration.
- Removed system tray icon and upstream branding controls.
- Added `--stop`, `--configure`, and single-instance mutex support.
- Moved settings to `%APPDATA%\RexRain\settings.ini`.

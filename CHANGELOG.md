# Changelog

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
- Still no tray icon; RexControls still owns lifecycle.

## [Unreleased] — 2026-11-25 docs sync

- Local README, PATH-MAP, CHANGELOG, and `.cursor/fabric-brief.json` pointer alignment (Fabric brief unchanged in-repo).


## [1.0.0] - 2026-08-27

- Initial RexRain fork from RainProject v2.2.1 for RexControls integration.
- Removed system tray icon and upstream branding controls.
- Added `--stop`, `--configure`, and single-instance mutex support.
- Moved settings to `%APPDATA%\RexRain\settings.ini`.

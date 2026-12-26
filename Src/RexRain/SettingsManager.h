#pragma once

#include <string>
#include <windows.h>

enum class SceneType : int
{
	Rain = 0,
	Snow = 1,
	Drizzle = 2,
	Storm = 3,
	Sleet = 4,
	Hail = 5,
	Fog = 6,
	Wind = 7,
	Thunderstorm = 8,
	Rainbow = 9,
	Leaves = 10,
	Blossoms = 11,
	Fireflies = 12,
	Pollen = 13,
	Butterflies = 14,
	Aurora = 15,
	Stars = 16,
	FirefliesRain = 17,
	Bokeh = 18,
	FilmGrain = 19,
	Matrix = 20,
	Ink = 21,
	Constellations = 22,
	LavaLamp = 23,
	Confetti = 24,
	AutoTime = 25,
	AutoSeason = 26,
	Holiday = 27,
	FollowWeather = 28,
	Count = 29
};

inline constexpr int kSceneTypeCount = static_cast<int>(SceneType::Count);

const wchar_t* SceneTypeName(SceneType type);
SceneType SceneTypeFromName(const wchar_t* name);
SceneType ResolveAutoScene(SceneType requested);

class Setting
{
public:
	bool loaded = false;
	int MaxParticles = 25;
	int WindSpeed = 3;
	COLORREF ParticleColor = 0x00AAAAAA;
	SceneType Scene = SceneType::Rain;
	bool AllowHide = false;
	bool SimpleSnowHeap = true;
	int Opacity = 85;
	int FallSpeed = 50;
	int ParticleSize = 50;
	bool PauseWhenIdle = false;
	bool PauseWhenFullscreen = true;
	bool WindowSplash = true;
	bool AudioReactive = false;
	bool MeltSnow = true;
	std::wstring EnabledMonitors; // empty = all; otherwise comma-separated display names
	std::wstring MonitorScenes; // optional name=Scene pairs, comma-separated

	Setting() = default;
};

class SettingsManager
{
	static SettingsManager* instance;
	std::wstring iniFilePath;
	Setting defaultSetting;

	SettingsManager();
	static std::wstring GetAppDataPath();
	void CreateINIFile() const;

public:
	static SettingsManager* GetInstance();
	void ReadSettings(Setting& setting) const;
	void WriteSettings(const Setting& setting) const;
	const std::wstring& IniPath() const { return iniFilePath; }
};

COLORREF DefaultParticleColorForTheme();
bool IsMonitorEnabled(const Setting& setting, const std::wstring& monitorName);
SceneType SceneForMonitor(const Setting& setting, const std::wstring& monitorName);

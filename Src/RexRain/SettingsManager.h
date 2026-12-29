#pragma once

#include <string>
#include <array>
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

using StarMix = std::array<int, 5>;
inline constexpr StarMix DefaultStarMix{50, 15, 15, 10, 10};
inline constexpr COLORREF StarAccents[] = {
	RGB(174,145,255), RGB(255,203,129), RGB(119,172,255), RGB(255,151,181)
};

// Largest remainders assign every last percentage point or particle.
inline StarMix AllocateStars(StarMix weights, int total, int fixed = -1)
{
	StarMix result{}, remainder{};
	if (fixed >= 0) weights[fixed] = 0;
	int sum = 0;
	for (int weight : weights) sum += weight;
	if (!sum)
	{
		weights = DefaultStarMix;
		if (fixed >= 0) weights[fixed] = 0;
		for (int weight : weights) sum += weight;
	}
	int left = total;
	for (int i = 0; i < 5; ++i)
	{
		result[i] = total * weights[i] / sum;
		remainder[i] = total * weights[i] % sum;
		left -= result[i];
	}
	while (left-- > 0)
	{
		int best = 0;
		for (int i = 1; i < 5; ++i)
			if (remainder[i] > remainder[best]) best = i;
		++result[best];
		remainder[best] = -1;
	}
	return result;
}

class Setting
{
public:
	bool loaded = false;
	int MaxParticles = 40;
	StarMix StarColors = DefaultStarMix;
	int WindSpeed = 1;
	COLORREF ParticleColor = 0x00FCFAB8;
	SceneType Scene = SceneType::Constellations;
	bool AllowHide = false;
	bool SimpleSnowHeap = true;
	int Opacity = 70;
	int FallSpeed = 60;
	int ParticleSize = 49;
	bool PauseWhenIdle = true;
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

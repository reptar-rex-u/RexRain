#include "SettingsManager.h"

#include <windows.h>
#include <string>
#include <shlobj.h>
#include <filesystem>
#include <cwctype>
#include <ctime>

SettingsManager* SettingsManager::instance = nullptr;

namespace
{
	const wchar_t* const mixKeys[] = {L"Primary", L"Violet", L"Gold", L"Blue", L"Rose"};
	const wchar_t* kSceneNames[kSceneTypeCount] = {
		L"Rain", L"Snow", L"Drizzle", L"Storm", L"Sleet", L"Hail", L"Fog", L"Wind",
		L"Thunderstorm", L"Rainbow", L"Leaves", L"Blossoms", L"Fireflies", L"Pollen",
		L"Butterflies", L"Aurora", L"Stars", L"FirefliesRain", L"Bokeh", L"FilmGrain",
		L"Matrix", L"Ink", L"Constellations", L"LavaLamp", L"Confetti", L"AutoTime",
		L"AutoSeason", L"Holiday", L"FollowWeather"
	};

	int ClampInt(int v, int lo, int hi)
	{
		if (v < lo) return lo;
		if (v > hi) return hi;
		return v;
	}

	bool EqualsIgnoreCase(const std::wstring& a, const wchar_t* b)
	{
		return _wcsicmp(a.c_str(), b) == 0;
	}
}

const wchar_t* SceneTypeName(const SceneType type)
{
	const int i = static_cast<int>(type);
	if (i < 0 || i >= kSceneTypeCount) return L"Rain";
	return kSceneNames[i];
}

SceneType SceneTypeFromName(const wchar_t* name)
{
	if (!name || !name[0]) return SceneType::Rain;
	for (int i = 0; i < kSceneTypeCount; ++i)
	{
		if (EqualsIgnoreCase(name, kSceneNames[i]))
			return i == 13 ? SceneType::Bokeh : i == 17 ? SceneType::Fireflies : static_cast<SceneType>(i);
	}
	return SceneType::Rain;
}

COLORREF DefaultParticleColorForTheme()
{
	DWORD value = 1;
	DWORD size = sizeof(value);
	RegGetValueW(HKEY_CURRENT_USER,
		L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
		L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &value, &size);
	// Dark theme: light particles. Light theme: darker particles so they read on pale wallpaper.
	return value == 0 ? 0x00D0D8E0 : 0x004A5A68;
}

bool IsMonitorEnabled(const Setting& setting, const std::wstring& monitorName)
{
	if (setting.EnabledMonitors.empty()) return true;
	std::wstring list = setting.EnabledMonitors;
	size_t start = 0;
	while (start < list.size())
	{
		size_t comma = list.find(L',', start);
		if (comma == std::wstring::npos) comma = list.size();
		std::wstring token = list.substr(start, comma - start);
		while (!token.empty() && iswspace(token.front())) token.erase(token.begin());
		while (!token.empty() && iswspace(token.back())) token.pop_back();
		if (!token.empty() && _wcsicmp(token.c_str(), monitorName.c_str()) == 0) return true;
		start = comma + 1;
	}
	return false;
}

SceneType ResolveAutoScene(const SceneType requested)
{
	SYSTEMTIME st{};
	GetLocalTime(&st);
	const int month = st.wMonth;
	const int hour = st.wHour;

	if (requested == SceneType::Holiday)
	{
		if (month == 12) return SceneType::Snow;
		if (month == 3 || month == 4) return SceneType::Blossoms;
		if (month == 10) return SceneType::Leaves;
		return SceneType::Fireflies;
	}

	if (requested == SceneType::AutoSeason)
	{
		if (month == 12 || month <= 2) return SceneType::Snow;
		if (month >= 3 && month <= 5) return SceneType::Blossoms;
		if (month >= 6 && month <= 8) return SceneType::Fireflies;
		return SceneType::Leaves;
	}

	if (requested == SceneType::AutoTime)
	{
		if (hour >= 21 || hour < 6) return SceneType::Stars;
		if (hour >= 6 && hour < 10) return SceneType::Bokeh;
		if (hour >= 17 && hour < 21) return SceneType::Rain;
		return SceneType::Bokeh;
	}

	return requested;
}

SettingsManager::SettingsManager()
{
	defaultSetting.ParticleColor = 0x00FCFAB8;
	const std::wstring appDataPath = GetAppDataPath();
	const std::wstring settingsDir = appDataPath + L"\\RexRain";
	std::error_code ec;
	std::filesystem::create_directories(settingsDir, ec);
	iniFilePath = settingsDir + L"\\settings.ini";
}

std::wstring SettingsManager::GetAppDataPath()
{
	wchar_t path[MAX_PATH];
	if (SUCCEEDED(SHGetFolderPath(NULL, CSIDL_APPDATA, NULL, 0, path)))
	{
		return { std::wstring(path) };
	}
	return L"";
}

void SettingsManager::CreateINIFile() const
{
	WriteSettings(defaultSetting);
}

SettingsManager* SettingsManager::GetInstance()
{
	if (!instance)
	{
		instance = new SettingsManager();
	}
	return instance;
}

void SettingsManager::ReadSettings(Setting& setting) const
{
	if (GetFileAttributes(iniFilePath.c_str()) == INVALID_FILE_ATTRIBUTES)
	{
		CreateINIFile();
	}

	for (int i = 0; i < 5; ++i)
		setting.StarColors[i] = ClampInt(GetPrivateProfileInt(L"Constellations", mixKeys[i],
			DefaultStarMix[i], iniFilePath.c_str()), 0, 100);
	setting.StarColors = AllocateStars(setting.StarColors, 100);

	setting.MaxParticles = ClampInt(GetPrivateProfileInt(L"Settings", L"MaxParticles", defaultSetting.MaxParticles, iniFilePath.c_str()), 5, 50);
	setting.WindSpeed = ClampInt(GetPrivateProfileInt(L"Settings", L"WindSpeed", defaultSetting.WindSpeed, iniFilePath.c_str()), -5, 5);

	wchar_t colorBuffer[10];
	GetPrivateProfileString(L"Settings", L"ParticleColor", nullptr, colorBuffer, 10, iniFilePath.c_str());
	setting.ParticleColor = colorBuffer[0] ? wcstoul(colorBuffer, nullptr, 16) : defaultSetting.ParticleColor;

	const int sceneInt = GetPrivateProfileInt(L"Settings", L"SceneType", -1, iniFilePath.c_str());
	if (sceneInt >= 0 && sceneInt < kSceneTypeCount)
	{
		setting.Scene = SceneTypeFromName(kSceneNames[sceneInt]);
	}
	else
	{
		// Legacy ParticleType: 0 rain, 1 snow
		const int legacy = GetPrivateProfileInt(L"Settings", L"ParticleType", 0, iniFilePath.c_str());
		setting.Scene = legacy == 1 ? SceneType::Snow : SceneType::Rain;
	}

	setting.AllowHide = GetPrivateProfileInt(L"Settings", L"AllowHide", defaultSetting.AllowHide, iniFilePath.c_str()) != 0;
	setting.SimpleSnowHeap = GetPrivateProfileInt(L"Settings", L"SimpleSnowHeap", defaultSetting.SimpleSnowHeap, iniFilePath.c_str()) != 0;
	setting.Opacity = ClampInt(GetPrivateProfileInt(L"Settings", L"Opacity", defaultSetting.Opacity, iniFilePath.c_str()), 10, 100);
	setting.FallSpeed = ClampInt(GetPrivateProfileInt(L"Settings", L"FallSpeed", defaultSetting.FallSpeed, iniFilePath.c_str()), 10, 100);
	setting.ParticleSize = ClampInt(GetPrivateProfileInt(L"Settings", L"ParticleSize", defaultSetting.ParticleSize, iniFilePath.c_str()), 10, 100);
	setting.PauseWhenIdle = GetPrivateProfileInt(L"Settings", L"PauseWhenIdle", defaultSetting.PauseWhenIdle, iniFilePath.c_str()) != 0;
	setting.PauseWhenFullscreen = GetPrivateProfileInt(L"Settings", L"PauseWhenFullscreen", defaultSetting.PauseWhenFullscreen, iniFilePath.c_str()) != 0;
	setting.WindowSplash = GetPrivateProfileInt(L"Settings", L"WindowSplash", defaultSetting.WindowSplash, iniFilePath.c_str()) != 0;
	setting.AudioReactive = GetPrivateProfileInt(L"Settings", L"AudioReactive", defaultSetting.AudioReactive, iniFilePath.c_str()) != 0;
	setting.MeltSnow = GetPrivateProfileInt(L"Settings", L"MeltSnow", defaultSetting.MeltSnow, iniFilePath.c_str()) != 0;

	wchar_t monitors[512];
	GetPrivateProfileString(L"Settings", L"EnabledMonitors", L"", monitors, 512, iniFilePath.c_str());
	setting.EnabledMonitors = monitors;

	wchar_t scenes[512];
	GetPrivateProfileString(L"Settings", L"MonitorScenes", L"", scenes, 512, iniFilePath.c_str());
	setting.MonitorScenes = scenes;
	setting.loaded = true;
}

void SettingsManager::WriteSettings(const Setting& setting) const
{
	for (int i = 0; i < 5; ++i)
		WritePrivateProfileString(L"Constellations", mixKeys[i], std::to_wstring(setting.StarColors[i]).c_str(), iniFilePath.c_str());
	WritePrivateProfileString(L"Settings", L"MaxParticles", std::to_wstring(setting.MaxParticles).c_str(), iniFilePath.c_str());
	WritePrivateProfileString(L"Settings", L"WindSpeed", std::to_wstring(setting.WindSpeed).c_str(), iniFilePath.c_str());
	wchar_t colorBuffer[10];
	swprintf_s(colorBuffer, 10, L"%08X", setting.ParticleColor);
	WritePrivateProfileString(L"Settings", L"ParticleColor", colorBuffer, iniFilePath.c_str());
	WritePrivateProfileString(L"Settings", L"SceneType", std::to_wstring(static_cast<int>(setting.Scene)).c_str(), iniFilePath.c_str());
	WritePrivateProfileString(L"Settings", L"ParticleType", std::to_wstring(setting.Scene == SceneType::Snow ? 1 : 0).c_str(), iniFilePath.c_str());
	WritePrivateProfileString(L"Settings", L"AllowHide", std::to_wstring(setting.AllowHide).c_str(), iniFilePath.c_str());
	WritePrivateProfileString(L"Settings", L"SimpleSnowHeap", std::to_wstring(setting.SimpleSnowHeap).c_str(), iniFilePath.c_str());
	WritePrivateProfileString(L"Settings", L"Opacity", std::to_wstring(setting.Opacity).c_str(), iniFilePath.c_str());
	WritePrivateProfileString(L"Settings", L"FallSpeed", std::to_wstring(setting.FallSpeed).c_str(), iniFilePath.c_str());
	WritePrivateProfileString(L"Settings", L"ParticleSize", std::to_wstring(setting.ParticleSize).c_str(), iniFilePath.c_str());
	WritePrivateProfileString(L"Settings", L"PauseWhenIdle", std::to_wstring(setting.PauseWhenIdle).c_str(), iniFilePath.c_str());
	WritePrivateProfileString(L"Settings", L"PauseWhenFullscreen", std::to_wstring(setting.PauseWhenFullscreen).c_str(), iniFilePath.c_str());
	WritePrivateProfileString(L"Settings", L"WindowSplash", std::to_wstring(setting.WindowSplash).c_str(), iniFilePath.c_str());
	WritePrivateProfileString(L"Settings", L"AudioReactive", std::to_wstring(setting.AudioReactive).c_str(), iniFilePath.c_str());
	WritePrivateProfileString(L"Settings", L"MeltSnow", std::to_wstring(setting.MeltSnow).c_str(), iniFilePath.c_str());
	WritePrivateProfileString(L"Settings", L"EnabledMonitors", setting.EnabledMonitors.c_str(), iniFilePath.c_str());
	WritePrivateProfileString(L"Settings", L"MonitorScenes", setting.MonitorScenes.c_str(), iniFilePath.c_str());
}

SceneType SceneForMonitor(const Setting& setting, const std::wstring& monitorName)
{
	if (setting.MonitorScenes.empty()) return setting.Scene;
	std::wstring list = setting.MonitorScenes;
	size_t start = 0;
	while (start < list.size())
	{
		size_t comma = list.find(L',', start);
		if (comma == std::wstring::npos) comma = list.size();
		std::wstring token = list.substr(start, comma - start);
		const size_t eq = token.find(L'=');
		if (eq != std::wstring::npos)
		{
			std::wstring name = token.substr(0, eq);
			std::wstring scene = token.substr(eq + 1);
			while (!name.empty() && iswspace(name.front())) name.erase(name.begin());
			while (!scene.empty() && iswspace(scene.front())) scene.erase(scene.begin());
			if (_wcsicmp(name.c_str(), monitorName.c_str()) == 0) return SceneTypeFromName(scene.c_str());
		}
		start = comma + 1;
	}
	return setting.Scene;
}

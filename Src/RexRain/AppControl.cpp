#include "AppControl.h"
#include "DisplayWindow.h"

#include <algorithm>

UINT WM_REXRAIN_SHOW_CONFIGURE = 0;
UINT WM_REXRAIN_RELOAD_SETTINGS = 0;

namespace
{
	bool EqualsIgnoreCase(const std::wstring& value, const wchar_t* literal)
	{
		return _wcsicmp(value.c_str(), literal) == 0;
	}

	BOOL CALLBACK CollectRexRainWindows(const HWND hwnd, const LPARAM lParam)
	{
		wchar_t className[64] = {};
		if (GetClassNameW(hwnd, className, 64) && wcscmp(className, REXRAIN_WINDOW_CLASS) == 0)
		{
			reinterpret_cast<std::vector<HWND>*>(lParam)->push_back(hwnd);
		}
		return TRUE;
	}

	bool StartsWithIgnoreCase(const std::wstring& value, const wchar_t* prefix)
	{
		const size_t n = wcslen(prefix);
		return value.size() >= n && _wcsnicmp(value.c_str(), prefix, n) == 0;
	}
}

LaunchOptions ParseLaunchOptions(const LPWSTR commandLine)
{
	LaunchOptions options;
	int argc = 0;
	LPWSTR* argv = CommandLineToArgvW(commandLine, &argc);
	if (!argv) return options;

	for (int i = 0; i < argc; ++i)
	{
		const std::wstring arg = argv[i];
		if (EqualsIgnoreCase(arg, L"--stop"))
		{
			options.runApp = false;
			options.stopExisting = true;
		}
		else if (EqualsIgnoreCase(arg, L"--configure"))
		{
			options.showConfigureOnStart = true;
			options.configureExisting = true;
		}
		else if (EqualsIgnoreCase(arg, L"--rain"))
		{
			options.hasSceneOverride = true;
			options.sceneOverride = SceneType::Rain;
		}
		else if (EqualsIgnoreCase(arg, L"--snow"))
		{
			options.hasSceneOverride = true;
			options.sceneOverride = SceneType::Snow;
		}
		else if (StartsWithIgnoreCase(arg, L"--scene="))
		{
			options.hasSceneOverride = true;
			options.sceneOverride = SceneTypeFromName(arg.c_str() + 8);
		}
		else if (EqualsIgnoreCase(arg, L"--scene") && i + 1 < argc)
		{
			options.hasSceneOverride = true;
			options.sceneOverride = SceneTypeFromName(argv[++i]);
		}
		else if (StartsWithIgnoreCase(arg, L"--intensity="))
		{
			options.hasIntensityOverride = true;
			options.intensityOverride = _wtoi(arg.c_str() + 12);
		}
		else if (EqualsIgnoreCase(arg, L"--intensity") && i + 1 < argc)
		{
			options.hasIntensityOverride = true;
			options.intensityOverride = _wtoi(argv[++i]);
		}
	}

	LocalFree(argv);
	return options;
}

void ApplyLaunchOverrides(const LaunchOptions& options)
{
	if (!options.hasSceneOverride && !options.hasIntensityOverride) return;
	Setting setting;
	SettingsManager::GetInstance()->ReadSettings(setting);
	if (options.hasSceneOverride) setting.Scene = options.sceneOverride;
	if (options.hasIntensityOverride)
	{
		int v = options.intensityOverride;
		if (v < 5) v = 5;
		if (v > 50) v = 50;
		setting.MaxParticles = v;
	}
	SettingsManager::GetInstance()->WriteSettings(setting);
}

bool AcquireInstanceMutex(HANDLE& mutex)
{
	mutex = CreateMutexW(nullptr, TRUE, REXRAIN_MUTEX_NAME);
	return mutex != nullptr && GetLastError() != ERROR_ALREADY_EXISTS;
}

void ReleaseInstanceMutex(const HANDLE mutex)
{
	if (mutex)
	{
		ReleaseMutex(mutex);
		CloseHandle(mutex);
	}
}

bool IsAnotherInstanceRunning()
{
	const HANDLE mutex = OpenMutexW(SYNCHRONIZE, FALSE, REXRAIN_MUTEX_NAME);
	if (!mutex) return false;
	CloseHandle(mutex);
	return true;
}

std::vector<HWND> FindRexRainWindows()
{
	std::vector<HWND> windows;
	EnumWindows(CollectRexRainWindows, reinterpret_cast<LPARAM>(&windows));
	return windows;
}

bool SignalRunningInstanceConfigure()
{
	if (WM_REXRAIN_SHOW_CONFIGURE == 0)
	{
		WM_REXRAIN_SHOW_CONFIGURE = RegisterWindowMessageW(L"RexRain_ShowConfigure");
	}
	const std::vector<HWND> windows = FindRexRainWindows();
	if (windows.empty()) return false;
	for (const HWND hwnd : windows) PostMessage(hwnd, WM_REXRAIN_SHOW_CONFIGURE, 0, 0);
	return true;
}

bool SignalRunningInstanceReload()
{
	if (WM_REXRAIN_RELOAD_SETTINGS == 0)
	{
		WM_REXRAIN_RELOAD_SETTINGS = RegisterWindowMessageW(L"RexRain_ReloadSettings");
	}
	const std::vector<HWND> windows = FindRexRainWindows();
	if (windows.empty()) return false;
	for (const HWND hwnd : windows) PostMessage(hwnd, WM_REXRAIN_RELOAD_SETTINGS, 0, 0);
	return true;
}

bool SignalRunningInstanceStop()
{
	const std::vector<HWND> windows = FindRexRainWindows();
	if (windows.empty()) return false;
	for (const HWND hwnd : windows) PostMessage(hwnd, WM_CLOSE, 0, 0);
	return true;
}

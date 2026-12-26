#pragma once

#include <windows.h>
#include <string>
#include <vector>
#include "SettingsManager.h"

constexpr wchar_t REXRAIN_WINDOW_CLASS[] = L"RexRainOverlay";
constexpr wchar_t REXRAIN_MUTEX_NAME[] = L"Global\\RexRain";

extern UINT WM_REXRAIN_SHOW_CONFIGURE;
extern UINT WM_REXRAIN_RELOAD_SETTINGS;

struct LaunchOptions
{
	bool runApp = true;
	bool showConfigureOnStart = false;
	bool stopExisting = false;
	bool configureExisting = false;
	bool hasSceneOverride = false;
	SceneType sceneOverride = SceneType::Rain;
	bool hasIntensityOverride = false;
	int intensityOverride = 25;
};

LaunchOptions ParseLaunchOptions(LPWSTR commandLine);
bool AcquireInstanceMutex(HANDLE& mutex);
void ReleaseInstanceMutex(HANDLE mutex);
bool IsAnotherInstanceRunning();
std::vector<HWND> FindRexRainWindows();
bool SignalRunningInstanceConfigure();
bool SignalRunningInstanceStop();
bool SignalRunningInstanceReload();
void ApplyLaunchOverrides(const LaunchOptions& options);

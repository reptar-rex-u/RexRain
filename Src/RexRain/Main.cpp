#include "DisplayWindow.h"
#include "Global.h"
#include "AppControl.h"
#include "GraphicsDevice.h"

#include <memory>
#include <algorithm>

extern bool gShowConfigureOnStart;
bool gRexRainExiting = false;

namespace
{
	void EnumerateMonitors(std::vector<MonitorData>& out)
	{
		out.clear();
		EnumDisplayMonitors(nullptr, nullptr, MonitorEnumProc, reinterpret_cast<LPARAM>(&out));
	}

	DisplayWindow* FindWindowForMonitor(const std::vector<std::unique_ptr<DisplayWindow>>& windows, const std::wstring& name)
	{
		for (const auto& window : windows)
		{
			if (window && window->MonitorName() == name) return window.get();
		}
		return nullptr;
	}

	void SyncMonitors(HINSTANCE hInstance, std::vector<std::unique_ptr<DisplayWindow>>& windows)
	{
		std::vector<MonitorData> monitors;
		EnumerateMonitors(monitors);

		windows.erase(std::remove_if(windows.begin(), windows.end(),
			[&](const std::unique_ptr<DisplayWindow>& window)
			{
				if (!window) return true;
				for (const auto& monitor : monitors)
				{
					if (monitor.Name == window->MonitorName()) return false;
				}
				return true;
			}), windows.end());

		for (const auto& monitor : monitors)
		{
			DisplayWindow* existing = FindWindowForMonitor(windows, monitor.Name);
			if (existing)
			{
				existing->ResizeToMonitor(monitor);
				continue;
			}
			auto created = std::make_unique<DisplayWindow>();
			if (SUCCEEDED(created->Initialize(hInstance, monitor)))
			{
				windows.push_back(std::move(created));
			}
		}
	}
}

int WINAPI wWinMain(
	const HINSTANCE hInstance,
	HINSTANCE /*hPrevInstance*/,
	PWSTR /*lpCmdLine*/,
	int /*nCmdShow*/
)
{
	if (WM_REXRAIN_SHOW_CONFIGURE == 0)
	{
		WM_REXRAIN_SHOW_CONFIGURE = RegisterWindowMessageW(L"RexRain_ShowConfigure");
	}
	if (WM_REXRAIN_RELOAD_SETTINGS == 0)
	{
		WM_REXRAIN_RELOAD_SETTINGS = RegisterWindowMessageW(L"RexRain_ReloadSettings");
	}

	const LaunchOptions options = ParseLaunchOptions(GetCommandLineW());
	if (options.stopExisting)
	{
		return SignalRunningInstanceStop() ? 0 : 1;
	}

	if (IsAnotherInstanceRunning())
	{
		if (options.hasSceneOverride || options.hasIntensityOverride)
		{
			ApplyLaunchOverrides(options);
			SignalRunningInstanceReload();
		}
		if (options.configureExisting || options.showConfigureOnStart)
		{
			return SignalRunningInstanceConfigure() ? 0 : 1;
		}
		return 0;
	}

	HANDLE instanceMutex = nullptr;
	if (!AcquireInstanceMutex(instanceMutex))
	{
		if (options.showConfigureOnStart) return SignalRunningInstanceConfigure() ? 0 : 1;
		return 0;
	}

	ApplyLaunchOverrides(options);
	gShowConfigureOnStart = options.showConfigureOnStart;

	HeapSetInformation(nullptr, HeapEnableTerminationOnCorruption, nullptr, 0);
	SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

	int exitCode = 0;
	if (SUCCEEDED(CoInitialize(NULL)))
	{
		std::vector<std::unique_ptr<DisplayWindow>> rainWindows;
		SyncMonitors(hInstance, rainWindows);

		if (!rainWindows.empty())
		{
			if (gShowConfigureOnStart) DisplayWindow::ShowConfigureDialog();

			bool running = true;
			while (running)
			{
				if (gMonitorsDirty)
				{
					gMonitorsDirty = false;
					SyncMonitors(hInstance, rainWindows);
				}

				HANDLE waitHandles[MAXIMUM_WAIT_OBJECTS];
				DWORD waitCount = 0;
				for (auto& rainWindow : rainWindows)
				{
					if (rainWindow && rainWindow->IsRenderable() && waitCount < MAXIMUM_WAIT_OBJECTS - 1)
					{
						waitHandles[waitCount++] = rainWindow->GetFrameLatencyWaitable();
					}
				}

				const DWORD waitResult = MsgWaitForMultipleObjectsEx(
					waitCount, waitHandles, 100, QS_ALLINPUT, MWMO_INPUTAVAILABLE);

				MSG msg;
				while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
				{
					if (msg.message == WM_QUIT)
					{
						running = false;
						break;
					}
					if (OptionsDialog::HandleKey(msg)) continue;
					TranslateMessage(&msg);
					DispatchMessage(&msg);
				}
				if (!running) break;

				HANDLE signaledHandle = nullptr;
				if (waitResult >= WAIT_OBJECT_0 && waitResult < WAIT_OBJECT_0 + waitCount)
				{
					signaledHandle = waitHandles[waitResult - WAIT_OBJECT_0];
				}
				const bool timedOut = (waitResult == WAIT_TIMEOUT);

				for (auto& rainWindow : rainWindows)
				{
					if (!rainWindow) continue;
					if (!rainWindow->IsRenderable())
					{
						rainWindow->Animate();
						continue;
					}

					const HANDLE h = rainWindow->GetFrameLatencyWaitable();
					if (timedOut || h == signaledHandle || WaitForSingleObject(h, 0) == WAIT_OBJECT_0)
					{
						rainWindow->Animate();
					}
				}
			}

			gRexRainExiting = true;
			rainWindows.clear();
		}
		else
		{
			exitCode = 1;
		}
		GraphicsDevice::Get().Shutdown();
		CoUninitialize();
	}

	ReleaseInstanceMutex(instanceMutex);
	return exitCode;
}

bool gShowConfigureOnStart = false;

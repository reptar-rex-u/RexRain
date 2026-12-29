#pragma once

#include <wrl.h>
#include <dxgi1_3.h>
#include <d3d11_2.h>
#include <d2d1_3.h>
#include <dcomp.h>
#include <wtsapi32.h>
#include <vector>
#include <memory>

#include "framework.h"
#ifdef SHOW_FPS
#include <dwrite.h>
#endif
#include "CallBackWindow.h"
#include "OptionDialog.h"
#include "SettingsManager.h"
#include "Scene.h"
#include "DisplayData.h"

using namespace Microsoft::WRL;

class __declspec(uuid("355F4E1D-8039-4078-BABD-8668FD2D1F7B")) RexRainIcon;

struct MonitorData
{
	RECT MonitorRect;
	std::wstring Name;
	bool IsPrimaryDisplay;

	MonitorData() : MonitorRect{0, 0, 0, 0}, IsPrimaryDisplay(false)
	{
	}
};

class DisplayWindow final : CallBackWindow
{
public:
	HRESULT Initialize(HINSTANCE hInstance, const MonitorData& monitorData);
	void Animate();
	void ApplyLiveSettings();
	void ResizeToMonitor(const MonitorData& monitorData);

	void OnSettingsChanged() override;

	~DisplayWindow() override;

	HANDLE GetFrameLatencyWaitable() const { return FrameLatencyWaitable; }
	bool IsRenderable() const { return !IsSessionLocked && !IsPaused && !IsDeviceLost && FrameLatencyWaitable != nullptr; }
	bool IsPrimary() const { return MonitorDat.IsPrimaryDisplay; }
	const std::wstring& MonitorName() const { return MonitorDat.Name; }
	HWND Hwnd() const { return WindowHandle; }

	static void ShowConfigureDialog();
	static Setting& Settings() { return GeneralSettings; }

private:
	ComPtr<IDXGISwapChain1> SwapChain;
	ComPtr<ID2D1DeviceContext> Dc;
	ComPtr<ID2D1DeviceContext3> Dc3;
	ComPtr<IDXGISurface2> Surface;
	ComPtr<ID2D1Bitmap1> Bitmap;
	ComPtr<IDCompositionDevice> DcompDevice;
	ComPtr<IDCompositionTarget> Target;
	ComPtr<IDCompositionVisual> Visual;

	HANDLE FrameLatencyWaitable = nullptr;

	static HINSTANCE AppInstance;
	static OptionsDialog* pOptionsDlg;

	double CurrentTime = -1.0;

	bool IsSessionLocked = false;
	bool IsDeviceLost = false;
	bool IsPaused = false;

#ifdef SHOW_FPS
	ComPtr<IDWriteFactory> DWriteFactory;
	ComPtr<IDWriteTextFormat> FpsTextFormat;
	ComPtr<ID2D1SolidColorBrush> FpsBrush;
	int FpsFrameCount = 0;
	double FpsElapsed = 0.0;
	float CurrentFps = 0.0f;
#endif

	static Setting GeneralSettings;

	std::unique_ptr<DisplayData> pDisplaySpecificData;
	std::unique_ptr<AmbientScene> Scene;
	SceneType ActiveScene = SceneType::Rain;
	MonitorData MonitorDat;
	HWND WindowHandle = nullptr;
	bool TrayAdded = false;

	static LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);

	void InitDirect2D(HWND hWnd);
	void ReleaseDeviceResources();
	HRESULT RecreateDeviceResources(HWND hWnd);

	void HandleWindowBoundsChange(HWND window, bool clearDrops);
	void HandleTaskBarChange() const;
	void FindSceneRect(RECT& sceneRect, float& scaleFactor) const;
	void EnsureScene();
	void UpdatePauseState();
	void AddTrayIcon();
	void RemoveTrayIcon();
	void ShowTrayMenu();
	void RequestExit();

	static double GetCurrentTimeInSeconds();

	static void SetInstanceToHwnd(HWND hWnd, LPARAM lParam);
	static DisplayWindow* GetInstanceFromHwnd(HWND hWnd);

	static UINT WmTaskbarCreated;
};

extern bool gMonitorsDirty;

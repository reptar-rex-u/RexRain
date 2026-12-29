#include "DisplayWindow.h"
#include "DisplayData.h"

#include <chrono>
#include <shellapi.h>
#include <commctrl.h>
#include <memory>

#pragma comment(lib, "wtsapi32.lib")
#ifdef SHOW_FPS
#pragma comment(lib, "dwrite.lib")
#endif

#include "Global.h"
#include "MathUtil.h"
#include "Resource.h"
#include "SettingsManager.h"
#include "AppControl.h"
#include "GraphicsDevice.h"
#include "WindowSurfaces.h"
#include "AudioMeter.h"
#include "RainScene.h"
#include "SnowScene.h"
#include "AmbientScenes.h"

#ifndef HINST_THISCOMPONENT
EXTERN_C IMAGE_DOS_HEADER __ImageBase;
#define HINST_THISCOMPONENT ((HINSTANCE)&__ImageBase)
#endif

struct ComException
{
	HRESULT Result;
	ComException(const HRESULT value) : Result(value) {}
};

void HR(const HRESULT result)
{
	if (S_OK != result) throw ComException(result);
}

enum TIMERS
{
	DELAY_TIMER = 1947,
	INTERVAL_TIMER = 1948
};

HINSTANCE DisplayWindow::AppInstance = nullptr;
OptionsDialog* DisplayWindow::pOptionsDlg = nullptr;
Setting DisplayWindow::GeneralSettings;
UINT DisplayWindow::WmTaskbarCreated = RegisterWindowMessage(L"TaskbarCreated");
bool gMonitorsDirty = false;

HRESULT DisplayWindow::Initialize(const HINSTANCE hInstance, const MonitorData& monitorData)
{
	MonitorDat = monitorData;
	AppInstance = hInstance;
	WNDCLASS wc = {};
	wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
	wc.hInstance = HINST_THISCOMPONENT;
	wc.lpszClassName = REXRAIN_WINDOW_CLASS;
	wc.style = CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc = WndProc;
	RegisterClass(&wc);

	constexpr DWORD exstyle = WS_EX_TRANSPARENT | WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW;
	constexpr DWORD style = WS_POPUP | WS_VISIBLE;

	const HWND window = CreateWindowEx(exstyle, wc.lpszClassName, L"RexRain", style,
	                                   monitorData.MonitorRect.left,
	                                   monitorData.MonitorRect.top,
	                                   monitorData.MonitorRect.right - monitorData.MonitorRect.left,
	                                   monitorData.MonitorRect.bottom - monitorData.MonitorRect.top,
	                                   nullptr, nullptr, HINST_THISCOMPONENT, this);

	WindowHandle = window;
	ShowWindow(window, SW_SHOW);

	if (!GeneralSettings.loaded)
	{
		SettingsManager::GetInstance()->ReadSettings(GeneralSettings);
	}

	OptionsDialog::SubscribeToChange(this);
	if (MonitorDat.IsPrimaryDisplay && !pOptionsDlg)
	{
		pOptionsDlg = new OptionsDialog(AppInstance, GeneralSettings);
		pOptionsDlg->Create();
	}

	InitDirect2D(window);
	pDisplaySpecificData = std::make_unique<DisplayData>(Dc.Get());
	pDisplaySpecificData->SetRainColor(GeneralSettings.ParticleColor);
	pDisplaySpecificData->SimpleSnowHeap = GeneralSettings.SimpleSnowHeap;
	HandleWindowBoundsChange(window, false);
	EnsureScene();

	if (GeneralSettings.AllowHide)
	{
		SetWindowPos(WindowHandle, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
	}

	if (MonitorDat.IsPrimaryDisplay)
	{
		AddTrayIcon();
	}

	return 0;
}

void DisplayWindow::AddTrayIcon()
{
	if (!WindowHandle) return;

	NOTIFYICONDATAW nid{};
	nid.cbSize = sizeof(nid);
	nid.hWnd = WindowHandle;
	nid.uID = ID_TRAY_APP_ICON;
	nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
	nid.uCallbackMessage = WM_TRAYICON;
	nid.hIcon = LoadIcon(AppInstance, MAKEINTRESOURCE(IDI_RAINCPPDXGI));
	wcscpy_s(nid.szTip, L"RexRain — right-click to configure");
	if (Shell_NotifyIconW(TrayAdded ? NIM_MODIFY : NIM_ADD, &nid))
	{
		TrayAdded = true;
	}
}

void DisplayWindow::RemoveTrayIcon()
{
	if (!TrayAdded || !WindowHandle) return;
	NOTIFYICONDATAW nid{};
	nid.cbSize = sizeof(nid);
	nid.hWnd = WindowHandle;
	nid.uID = ID_TRAY_APP_ICON;
	Shell_NotifyIconW(NIM_DELETE, &nid);
	TrayAdded = false;
}

void DisplayWindow::ShowTrayMenu()
{
	HMENU menu = CreatePopupMenu();
	if (!menu) return;
	AppendMenuW(menu, MF_STRING, ID_TRAY_CONFIGURE, L"Configure");
	AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
	AppendMenuW(menu, MF_STRING, ID_TRAY_EXIT, L"Exit");

	POINT pt{};
	GetCursorPos(&pt);
	SetForegroundWindow(WindowHandle);
	TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, pt.x, pt.y, 0, WindowHandle, nullptr);
	PostMessage(WindowHandle, WM_NULL, 0, 0);
	DestroyMenu(menu);
}

void DisplayWindow::RequestExit()
{
	extern bool gRexRainExiting;
	gRexRainExiting = true;
	RemoveTrayIcon();
	for (const HWND hwnd : FindRexRainWindows())
	{
		PostMessage(hwnd, WM_CLOSE, 0, 0);
	}
}

void DisplayWindow::OnSettingsChanged()
{
	ApplyLiveSettings();
}

void DisplayWindow::ApplyLiveSettings()
{
	if (pDisplaySpecificData)
	{
		pDisplaySpecificData->SetRainColor(GeneralSettings.ParticleColor);
		if (pDisplaySpecificData->SimpleSnowHeap != GeneralSettings.SimpleSnowHeap)
		{
			pDisplaySpecificData->ApplySnowHeapMode(GeneralSettings.SimpleSnowHeap);
		}
	}

	if (WindowHandle)
	{
		SetWindowPos(WindowHandle, GeneralSettings.AllowHide ? HWND_NOTOPMOST : HWND_TOPMOST,
			0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
		ShowWindow(WindowHandle, IsMonitorEnabled(GeneralSettings, MonitorDat.Name) ? SW_SHOW : SW_HIDE);
	}

	EnsureScene();
	SettingsManager::GetInstance()->WriteSettings(GeneralSettings);
}

void DisplayWindow::EnsureScene()
{
	if (!pDisplaySpecificData) return;
	const SceneType wanted = SceneForMonitor(GeneralSettings, MonitorDat.Name);
	if (Scene && ActiveScene == wanted) return;

	ActiveScene = wanted;
	Scene.reset(CreateScene(wanted));
	if (auto* rain = dynamic_cast<RainScene*>(Scene.get())) rain->SetOverlayWindow(WindowHandle, MonitorDat.MonitorRect);
	if (auto* snow = dynamic_cast<SnowScene*>(Scene.get())) snow->SetOverlayWindow(WindowHandle, MonitorDat.MonitorRect);
	if (auto* composite = dynamic_cast<CompositeScene*>(Scene.get())) composite->SetOverlayWindow(WindowHandle, MonitorDat.MonitorRect);
	Scene->Reset(pDisplaySpecificData.get(), GeneralSettings);
}

void DisplayWindow::ResizeToMonitor(const MonitorData& monitorData)
{
	MonitorDat = monitorData;
	if (!WindowHandle) return;
	SetWindowPos(WindowHandle, nullptr,
		monitorData.MonitorRect.left, monitorData.MonitorRect.top,
		monitorData.MonitorRect.right - monitorData.MonitorRect.left,
		monitorData.MonitorRect.bottom - monitorData.MonitorRect.top,
		SWP_NOZORDER | SWP_NOACTIVATE);
	HandleWindowBoundsChange(WindowHandle, true);
}

LRESULT DisplayWindow::WndProc(const HWND hWnd, const UINT message, const WPARAM wParam, const LPARAM lParam)
{
	static UINT_PTR timerId = 0;

	if (WmTaskbarCreated != 0 && message == WmTaskbarCreated)
	{
		DisplayWindow* pThis = GetInstanceFromHwnd(hWnd);
		if (pThis)
		{
			pThis->HandleTaskBarChange();
			if (pThis->MonitorDat.IsPrimaryDisplay) pThis->AddTrayIcon();
		}
		return 0;
	}

	if (message == WM_TRAYICON)
	{
		DisplayWindow* pThis = GetInstanceFromHwnd(hWnd);
		if (!pThis) return 0;
		if (lParam == WM_RBUTTONUP || lParam == WM_CONTEXTMENU)
		{
			pThis->ShowTrayMenu();
		}
		else if (lParam == WM_LBUTTONDBLCLK)
		{
			ShowConfigureDialog();
		}
		return 0;
	}

	if (WM_REXRAIN_SHOW_CONFIGURE != 0 && message == WM_REXRAIN_SHOW_CONFIGURE)
	{
		if (pOptionsDlg) pOptionsDlg->Show();
		return 0;
	}

	if (WM_REXRAIN_RELOAD_SETTINGS != 0 && message == WM_REXRAIN_RELOAD_SETTINGS)
	{
		SettingsManager::GetInstance()->ReadSettings(GeneralSettings);
		DisplayWindow* pThis = GetInstanceFromHwnd(hWnd);
		if (pThis) pThis->ApplyLiveSettings();
		if (pOptionsDlg) pOptionsDlg->SyncFromSettings(GeneralSettings);
		return 0;
	}

	switch (message)
	{
	case WM_NCCREATE:
		SetInstanceToHwnd(hWnd, lParam);
		break;
	case WM_CREATE:
		SetTimer(hWnd, INTERVAL_TIMER, 2000, nullptr);
		WTSRegisterSessionNotification(hWnd, NOTIFY_FOR_THIS_SESSION);
		break;
	case WM_CLOSE:
	{
		extern bool gRexRainExiting;
		gRexRainExiting = true;
		DestroyWindow(hWnd);
		return 0;
	}
	case WM_DESTROY:
	{
		WTSUnRegisterSessionNotification(hWnd);
		DisplayWindow* pThis = GetInstanceFromHwnd(hWnd);
		if (pThis && pThis->MonitorDat.IsPrimaryDisplay)
		{
			pThis->RemoveTrayIcon();
			SettingsManager::GetInstance()->WriteSettings(GeneralSettings);
		}
		extern bool gRexRainExiting;
		if (gRexRainExiting) PostQuitMessage(0);
		return 0;
	}
	case WM_DISPLAYCHANGE:
	case WM_DPICHANGED:
		gMonitorsDirty = true;
		if (timerId != 0) KillTimer(hWnd, timerId);
		timerId = SetTimer(hWnd, DELAY_TIMER, 1000, nullptr);
		break;
	case WM_TIMER:
		if (wParam == DELAY_TIMER)
		{
			DisplayWindow* pThis = GetInstanceFromHwnd(hWnd);
			if (pThis) pThis->HandleWindowBoundsChange(hWnd, true);
			KillTimer(hWnd, DELAY_TIMER);
			timerId = 0;
		}
		if (wParam == INTERVAL_TIMER)
		{
			DisplayWindow* pThis = GetInstanceFromHwnd(hWnd);
			if (pThis) pThis->HandleTaskBarChange();
		}
		break;
	case WM_COMMAND:
		if (LOWORD(wParam) == ID_TRAY_CONFIGURE)
		{
			ShowConfigureDialog();
		}
		else if (LOWORD(wParam) == ID_TRAY_EXIT)
		{
			DisplayWindow* pThis = GetInstanceFromHwnd(hWnd);
			if (pThis) pThis->RequestExit();
		}
		break;
	case WM_SETTINGCHANGE:
		if (wParam == SPI_SETWORKAREA)
		{
			DisplayWindow* pThis = GetInstanceFromHwnd(hWnd);
			if (pThis) pThis->HandleTaskBarChange();
		}
		break;
	case WM_WTSSESSION_CHANGE:
	{
		DisplayWindow* pThis = GetInstanceFromHwnd(hWnd);
		if (!pThis) break;
		if (wParam == WTS_SESSION_LOCK) pThis->IsSessionLocked = true;
		else if (wParam == WTS_SESSION_UNLOCK) pThis->IsSessionLocked = false;
		break;
	}
	case WM_NCHITTEST:
	{
		LRESULT hit = DefWindowProc(hWnd, message, wParam, lParam);
		if (hit == HTCLIENT) hit = HTCAPTION;
		return hit;
	}
	default:
		break;
	}
	return DefWindowProc(hWnd, message, wParam, lParam);
}

double DisplayWindow::GetCurrentTimeInSeconds()
{
	using namespace std::chrono;
	return duration<double>(high_resolution_clock::now().time_since_epoch()).count();
}

void DisplayWindow::UpdatePauseState()
{
	IsPaused = false;
	if (!IsMonitorEnabled(GeneralSettings, MonitorDat.Name))
	{
		IsPaused = true;
		return;
	}
	if (GeneralSettings.PauseWhenFullscreen && IsMonitorCoveredByFullscreen(WindowHandle, MonitorDat.MonitorRect))
	{
		IsPaused = true;
		return;
	}
	if (GeneralSettings.PauseWhenIdle && IsUserIdle(60000))
	{
		IsPaused = true;
	}
}

void DisplayWindow::Animate()
{
	if (IsSessionLocked) return;
	UpdatePauseState();
	if (IsPaused) return;

	if (GeneralSettings.AudioReactive) AudioMeter::Get().Tick();

	if (IsDeviceLost)
	{
		ReleaseDeviceResources();
		if (SUCCEEDED(RecreateDeviceResources(WindowHandle)))
		{
			IsDeviceLost = false;
			CurrentTime = -1.0;
		}
		else return;
	}

	const double newTime = GetCurrentTimeInSeconds();
	float deltaSeconds;
	if (CurrentTime < 0) deltaSeconds = 1.0f / 60.0f;
	else
	{
		const double elapsed = newTime - CurrentTime;
		deltaSeconds = static_cast<float>(elapsed > 0.05 ? 0.05 : elapsed);
	}
	CurrentTime = newTime;

#ifdef SHOW_FPS
	FpsFrameCount++;
	FpsElapsed += deltaSeconds;
	if (FpsElapsed >= 0.5)
	{
		CurrentFps = static_cast<float>(FpsFrameCount / FpsElapsed);
		FpsFrameCount = 0;
		FpsElapsed = 0.0;
	}
#endif

	EnsureScene();
	if (Scene) Scene->Update(deltaSeconds, CurrentTime, GeneralSettings, pDisplaySpecificData.get());

	try
	{
		Dc->BeginDraw();
		Dc->Clear();
		if (Scene)
		{
			const auto& r = pDisplaySpecificData->SceneRect;
			Dc->PushAxisAlignedClip(D2D1::RectF(float(r.left), float(r.top), float(r.right), float(r.bottom)), D2D1_ANTIALIAS_MODE_ALIASED);
			Scene->Draw(Dc.Get(), Dc3.Get(), pDisplaySpecificData.get(), GeneralSettings);
			Dc->PopAxisAlignedClip();
		}
#ifdef SHOW_FPS
		{
			wchar_t fpsText[32];
			swprintf_s(fpsText, L"FPS: %.1f", CurrentFps);
			const D2D1_SIZE_F size = Dc->GetSize();
			const D2D1_RECT_F rect = D2D1::RectF(size.width - 100.0f, 6.0f, size.width - 6.0f, 26.0f);
			Dc->DrawText(fpsText, static_cast<UINT32>(wcslen(fpsText)), FpsTextFormat.Get(), rect, FpsBrush.Get());
		}
#endif
		const HRESULT endDrawHr = Dc->EndDraw();
		if (FAILED(endDrawHr))
		{
			IsDeviceLost = true;
			return;
		}
		if (FAILED(SwapChain->Present(1, 0))) IsDeviceLost = true;
	}
	catch (const ComException&)
	{
		IsDeviceLost = true;
	}
}

void DisplayWindow::ShowConfigureDialog()
{
	if (pOptionsDlg) pOptionsDlg->Show();
}

void DisplayWindow::InitDirect2D(const HWND hWnd)
{
	HR(GraphicsDevice::Get().EnsureCreated());
	auto& gpu = GraphicsDevice::Get();

	DXGI_SWAP_CHAIN_DESC1 description = {};
	description.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
	description.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	description.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
	description.BufferCount = 2;
	description.SampleDesc.Count = 1;
	description.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;
	description.Flags = DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT;

	RECT rect = {};
	GetClientRect(hWnd, &rect);
	description.Width = rect.right - rect.left;
	description.Height = rect.bottom - rect.top;

	HR(gpu.Factory()->CreateSwapChainForComposition(gpu.Dxgi(), &description, nullptr, SwapChain.GetAddressOf()));

	{
		ComPtr<IDXGISwapChain2> swapChain2;
		HR(SwapChain.As(&swapChain2));
		HR(swapChain2->SetMaximumFrameLatency(1));
		FrameLatencyWaitable = swapChain2->GetFrameLatencyWaitableObject();
	}

	HR(gpu.D2Device()->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, Dc.GetAddressOf()));
	HR(Dc.As(&Dc3));
	HR(SwapChain->GetBuffer(0, __uuidof(Surface), reinterpret_cast<void**>(Surface.GetAddressOf())));

	D2D1_BITMAP_PROPERTIES1 properties = {};
	properties.pixelFormat.alphaMode = D2D1_ALPHA_MODE_PREMULTIPLIED;
	properties.pixelFormat.format = DXGI_FORMAT_B8G8R8A8_UNORM;
	properties.bitmapOptions = D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW;
	HR(Dc->CreateBitmapFromDxgiSurface(Surface.Get(), properties, Bitmap.GetAddressOf()));
	Dc->SetTarget(Bitmap.Get());

	HR(DCompositionCreateDevice(gpu.Dxgi(), __uuidof(DcompDevice), reinterpret_cast<void**>(DcompDevice.GetAddressOf())));
	HR(DcompDevice->CreateTargetForHwnd(hWnd, true, Target.GetAddressOf()));
	HR(DcompDevice->CreateVisual(Visual.GetAddressOf()));
	HR(Visual->SetContent(SwapChain.Get()));
	HR(Target->SetRoot(Visual.Get()));
	HR(DcompDevice->Commit());

#ifdef SHOW_FPS
	HR(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
	                       reinterpret_cast<IUnknown**>(DWriteFactory.GetAddressOf())));
	HR(DWriteFactory->CreateTextFormat(L"Segoe UI", nullptr,
	                                   DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL,
	                                   DWRITE_FONT_STRETCH_NORMAL, 14.0f, L"en-us",
	                                   FpsTextFormat.GetAddressOf()));
	HR(Dc->CreateSolidColorBrush(D2D1::ColorF(1.0f, 1.0f, 0.0f, 0.85f), FpsBrush.GetAddressOf()));
#endif
}

void DisplayWindow::HandleWindowBoundsChange(const HWND window, const bool clearDrops)
{
	RECT sceneRect;
	float scaleFactor = 1.0f;
	FindSceneRect(sceneRect, scaleFactor);
	if (sceneRect != pDisplaySpecificData->SceneRect)
	{
		pDisplaySpecificData->SetSceneBounds(sceneRect, scaleFactor);
		if (Scene && clearDrops) Scene->OnSceneBoundsChanged(pDisplaySpecificData.get(), GeneralSettings);
	}
	(void)window;
}

void DisplayWindow::HandleTaskBarChange() const
{
	RECT sceneRect;
	float scaleFactor = 1.0f;
	FindSceneRect(sceneRect, scaleFactor);
	if (sceneRect != pDisplaySpecificData->SceneRect)
	{
		pDisplaySpecificData->SetSceneBounds(sceneRect, scaleFactor);
	}
}

void DisplayWindow::FindSceneRect(RECT& sceneRect, float& scaleFactor) const
{
	static std::vector<MonitorData> monitorDataList;
	monitorDataList.clear();
	EnumDisplayMonitors(nullptr, nullptr, MonitorEnumProc, reinterpret_cast<LPARAM>(&monitorDataList));
	for (const auto& monitorData : monitorDataList)
	{
		if (monitorData.Name == MonitorDat.Name)
		{
			HWND hTaskbarWnd = nullptr;
			if (MonitorDat.IsPrimaryDisplay)
			{
				hTaskbarWnd = FindWindow(L"Shell_traywnd", nullptr);
			}
			else
			{
				while ((hTaskbarWnd = FindWindowEx(nullptr, hTaskbarWnd, L"Shell_SecondaryTrayWnd", nullptr)) != nullptr)
				{
					const HMONITOR hMonitor = MonitorFromWindow(hTaskbarWnd, MONITOR_DEFAULTTONEAREST);
					MONITORINFOEX monitorInfo;
					monitorInfo.cbSize = sizeof(monitorInfo);
					if (GetMonitorInfo(hMonitor, &monitorInfo) && monitorInfo.szDevice == MonitorDat.Name)
					{
						break;
					}
				}
			}

			if (hTaskbarWnd == nullptr)
			{
				sceneRect = MathUtil::NormalizeRect(monitorData.MonitorRect, monitorData.MonitorRect.top, monitorData.MonitorRect.left);
				scaleFactor = static_cast<float>(monitorData.MonitorRect.bottom - monitorData.MonitorRect.top) / 1080.0f;
				break;
			}

			RECT taskBarRect;
			GetWindowRect(hTaskbarWnd, &taskBarRect);
			RECT desktopRect = monitorData.MonitorRect;
			const int monitorHeight = desktopRect.bottom - desktopRect.top;
			scaleFactor = static_cast<float>(monitorHeight) / 1080.0f;

			const HWND hwndFG = GetForegroundWindow();
			if (hwndFG && hwndFG != WindowHandle)
			{
				RECT fgRect = {};
				GetWindowRect(hwndFG, &fgRect);
				if (fgRect.left <= desktopRect.left && fgRect.top <= desktopRect.top &&
					fgRect.right >= desktopRect.right && fgRect.bottom >= desktopRect.bottom)
				{
					sceneRect = MathUtil::NormalizeRect(desktopRect, desktopRect.top, desktopRect.left);
					break;
				}
			}

			if ((taskBarRect.top >= desktopRect.bottom - 4) ||
				(taskBarRect.right <= desktopRect.left + 2) ||
				(taskBarRect.bottom <= desktopRect.top + 4) ||
				(taskBarRect.left >= desktopRect.right - 2))
			{
				sceneRect = desktopRect;
			}
			else
			{
				sceneRect = MathUtil::SubtractRect(desktopRect, taskBarRect);
				if (sceneRect.left - sceneRect.right == 0) sceneRect = desktopRect;
			}

			sceneRect = MathUtil::NormalizeRect(sceneRect, desktopRect.top, desktopRect.left);
			break;
		}
	}
}

void DisplayWindow::SetInstanceToHwnd(const HWND hWnd, const LPARAM lParam)
{
	DisplayWindow* pThis = static_cast<DisplayWindow*>(reinterpret_cast<CREATESTRUCT*>(lParam)->lpCreateParams);
	SetWindowLongPtr(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pThis));
}

DisplayWindow* DisplayWindow::GetInstanceFromHwnd(const HWND hWnd)
{
	return reinterpret_cast<DisplayWindow*>(GetWindowLongPtr(hWnd, GWLP_USERDATA));
}

void DisplayWindow::ReleaseDeviceResources()
{
	if (Dc) Dc->SetTarget(nullptr);
#ifdef SHOW_FPS
	FpsBrush.Reset();
	FpsTextFormat.Reset();
	DWriteFactory.Reset();
#endif
	Bitmap.Reset();
	Surface.Reset();
	if (FrameLatencyWaitable)
	{
		CloseHandle(FrameLatencyWaitable);
		FrameLatencyWaitable = nullptr;
	}
	SwapChain.Reset();
	Target.Reset();
	Visual.Reset();
	DcompDevice.Reset();
	Dc3.Reset();
	Dc.Reset();
}

HRESULT DisplayWindow::RecreateDeviceResources(const HWND hWnd)
{
	try
	{
		InitDirect2D(hWnd);
		pDisplaySpecificData = std::make_unique<DisplayData>(Dc.Get());
		pDisplaySpecificData->SetRainColor(GeneralSettings.ParticleColor);
		pDisplaySpecificData->SimpleSnowHeap = GeneralSettings.SimpleSnowHeap;
		HandleWindowBoundsChange(hWnd, true);
		ActiveScene = SceneType::Count;
		EnsureScene();
		return S_OK;
	}
	catch (const ComException&)
	{
		return E_FAIL;
	}
}

DisplayWindow::~DisplayWindow()
{
	OptionsDialog::Unsubscribe(this);
	Scene.reset();
	RemoveTrayIcon();
	if (MonitorDat.IsPrimaryDisplay && pOptionsDlg)
	{
		delete pOptionsDlg;
		pOptionsDlg = nullptr;
	}
	if (WindowHandle)
	{
		DestroyWindow(WindowHandle);
		WindowHandle = nullptr;
	}
	if (FrameLatencyWaitable)
	{
		CloseHandle(FrameLatencyWaitable);
		FrameLatencyWaitable = nullptr;
	}
}

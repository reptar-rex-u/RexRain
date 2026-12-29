#include "OptionDialog.h"
#include "Resource.h"
#include "DisplayWindow.h"
#include <iterator>
#include <algorithm>
#include "ConfigureStyle.h"

OptionsDialog* OptionsDialog::pThis;
std::vector<CallBackWindow*> OptionsDialog::subscribers;

namespace
{
	// Keep the weather family together and ordered from the lightest rain to
	// the most energetic storm. Pollen and FirefliesRain remain readable for
	// old command lines, but are intentionally not offered in Configure.
	constexpr SceneType kSceneOrder[] = {
		SceneType::Drizzle, SceneType::Rainbow, SceneType::Rain, SceneType::Sleet, SceneType::Hail,
		SceneType::Storm, SceneType::Thunderstorm,
		SceneType::Snow, SceneType::Fog, SceneType::Wind, SceneType::Leaves,
		SceneType::Blossoms, SceneType::Fireflies, SceneType::Butterflies,
		SceneType::Aurora, SceneType::Stars, SceneType::Bokeh, SceneType::FilmGrain,
		SceneType::Matrix, SceneType::Ink, SceneType::Constellations,
		SceneType::LavaLamp, SceneType::Confetti, SceneType::AutoTime,
		SceneType::AutoSeason, SceneType::Holiday, SceneType::FollowWeather
	};

	int SceneOrderIndex(SceneType scene)
	{
		for (int i = 0; i < static_cast<int>(std::size(kSceneOrder)); ++i)
			if (kSceneOrder[i] == scene) return i;
		return 2;
	}
}

OptionsDialog::OptionsDialog(const HINSTANCE hInstance, const Setting& settings)
	: hInstance(hInstance), hDialog(nullptr), Current(settings)
{
	pThis = this;
}

OptionsDialog::~OptionsDialog()
{
	if (hDialog) DestroyWindow(hDialog);
	if (GraphicsToken) Gdiplus::GdiplusShutdown(GraphicsToken);
	pThis = nullptr;
}

bool OptionsDialog::HandleKey(MSG& msg)
{
	return msg.message >= WM_KEYFIRST && msg.message <= WM_KEYLAST && pThis &&
		IsWindowVisible(pThis->hDialog) && IsDialogMessage(pThis->hDialog,&msg);
}

void OptionsDialog::Unsubscribe(CallBackWindow* subscriber)
{
	subscribers.erase(std::remove(subscribers.begin(),subscribers.end(),subscriber),subscribers.end());
}

void OptionsDialog::SubscribeToChange(CallBackWindow* subscriber)
{
	subscribers.push_back(subscriber);
}

bool OptionsDialog::Create()
{
	INITCOMMONCONTROLSEX icex;
	icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
	icex.dwICC = ICC_BAR_CLASSES | ICC_STANDARD_CLASSES;
	InitCommonControlsEx(&icex);

	hDialog = CreateDialogParam(hInstance, MAKEINTRESOURCE(IDD_DIALOGB), nullptr, reinterpret_cast<DLGPROC>(DialogProc), 0);
	return hDialog != nullptr;
}

void OptionsDialog::Show() const
{
	ShowWindow(hDialog, SW_SHOW);
	SetForegroundWindow(hDialog);
}

void OptionsDialog::SyncFromSettings(const Setting& settings)
{
	Current = settings;
	if (hDialog) WriteControls(hDialog);
}

void OptionsDialog::PushToSubscribers()
{
	DisplayWindow::Settings() = Current;
	DisplayWindow::Settings().loaded = true;
	SettingsManager::GetInstance()->WriteSettings(Current);
	for (CallBackWindow* subscriber : subscribers) subscriber->OnSettingsChanged();
}

void OptionsDialog::UpdateStarMix(HWND hWnd) const
{
	for (int i = 0; i < 5; ++i)
		SendDlgItemMessage(hWnd, IDC_MIX_SLIDER+i, TBM_SETPOS, TRUE, Current.StarColors[i]);
	InvalidateRect(hWnd,nullptr,FALSE);
	InvalidateRect(GetDlgItem(hWnd, IDC_BUTTON_SHOW_COLOR),nullptr,FALSE);
}

void OptionsDialog::ShowStarMix(HWND hWnd)
{
	Configure::Layout(hWnd, Scale, Current.Scene == SceneType::Constellations);
	UpdateStarMix(hWnd);
}

void OptionsDialog::WriteControls(HWND hWnd)
{
	ShowStarMix(hWnd);
	SendMessage(GetDlgItem(hWnd, IDC_SLIDER), TBM_SETPOS, TRUE, Current.MaxParticles);
	SendMessage(GetDlgItem(hWnd, IDC_SLIDER2), TBM_SETPOS, TRUE, Current.WindSpeed);
	SendMessage(GetDlgItem(hWnd, IDC_SLIDER_OPACITY), TBM_SETPOS, TRUE, Current.Opacity);
	SendMessage(GetDlgItem(hWnd, IDC_SLIDER_SPEED), TBM_SETPOS, TRUE, Current.FallSpeed);
	SendMessage(GetDlgItem(hWnd, IDC_SLIDER_SIZE), TBM_SETPOS, TRUE, Current.ParticleSize);
	SendMessage(GetDlgItem(hWnd, IDC_COMBO_SCENE), CB_SETCURSEL, static_cast<WPARAM>(SceneOrderIndex(Current.Scene)), 0);
	SendMessage(GetDlgItem(hWnd, IDC_CHECK_SIMPLE_SNOW), BM_SETCHECK, Current.SimpleSnowHeap ? BST_CHECKED : BST_UNCHECKED, 0);
	SendMessage(GetDlgItem(hWnd, IDC_CHECK_ALLOW_HIDE), BM_SETCHECK, Current.AllowHide ? BST_CHECKED : BST_UNCHECKED, 0);
	SendMessage(GetDlgItem(hWnd, IDC_CHECK_PAUSE_IDLE), BM_SETCHECK, Current.PauseWhenIdle ? BST_CHECKED : BST_UNCHECKED, 0);
	SendMessage(GetDlgItem(hWnd, IDC_CHECK_PAUSE_FULLSCREEN), BM_SETCHECK, Current.PauseWhenFullscreen ? BST_CHECKED : BST_UNCHECKED, 0);
	SendMessage(GetDlgItem(hWnd, IDC_CHECK_WINDOW_SPLASH), BM_SETCHECK, Current.WindowSplash ? BST_CHECKED : BST_UNCHECKED, 0);
	SendMessage(GetDlgItem(hWnd, IDC_CHECK_AUDIO), BM_SETCHECK, Current.AudioReactive ? BST_CHECKED : BST_UNCHECKED, 0);
	SendMessage(GetDlgItem(hWnd, IDC_CHECK_MELT), BM_SETCHECK, Current.MeltSnow ? BST_CHECKED : BST_UNCHECKED, 0);
}

void OptionsDialog::ReadControls(HWND hWnd)
{
	Current.MaxParticles = static_cast<int>(SendMessage(GetDlgItem(hWnd, IDC_SLIDER), TBM_GETPOS, 0, 0));
	Current.WindSpeed = static_cast<int>(SendMessage(GetDlgItem(hWnd, IDC_SLIDER2), TBM_GETPOS, 0, 0));
	Current.Opacity = static_cast<int>(SendMessage(GetDlgItem(hWnd, IDC_SLIDER_OPACITY), TBM_GETPOS, 0, 0));
	Current.FallSpeed = static_cast<int>(SendMessage(GetDlgItem(hWnd, IDC_SLIDER_SPEED), TBM_GETPOS, 0, 0));
	Current.ParticleSize = static_cast<int>(SendMessage(GetDlgItem(hWnd, IDC_SLIDER_SIZE), TBM_GETPOS, 0, 0));
	const int sel = static_cast<int>(SendMessage(GetDlgItem(hWnd, IDC_COMBO_SCENE), CB_GETCURSEL, 0, 0));
	if (sel >= 0 && sel < static_cast<int>(std::size(kSceneOrder))) Current.Scene = kSceneOrder[sel];
	Current.SimpleSnowHeap = SendMessage(GetDlgItem(hWnd, IDC_CHECK_SIMPLE_SNOW), BM_GETCHECK, 0, 0) == BST_CHECKED;
	Current.AllowHide = SendMessage(GetDlgItem(hWnd, IDC_CHECK_ALLOW_HIDE), BM_GETCHECK, 0, 0) == BST_CHECKED;
	Current.PauseWhenIdle = SendMessage(GetDlgItem(hWnd, IDC_CHECK_PAUSE_IDLE), BM_GETCHECK, 0, 0) == BST_CHECKED;
	Current.PauseWhenFullscreen = SendMessage(GetDlgItem(hWnd, IDC_CHECK_PAUSE_FULLSCREEN), BM_GETCHECK, 0, 0) == BST_CHECKED;
	Current.WindowSplash = SendMessage(GetDlgItem(hWnd, IDC_CHECK_WINDOW_SPLASH), BM_GETCHECK, 0, 0) == BST_CHECKED;
	Current.AudioReactive = SendMessage(GetDlgItem(hWnd, IDC_CHECK_AUDIO), BM_GETCHECK, 0, 0) == BST_CHECKED;
	Current.MeltSnow = SendMessage(GetDlgItem(hWnd, IDC_CHECK_MELT), BM_GETCHECK, 0, 0) == BST_CHECKED;
}

LRESULT CALLBACK OptionsDialog::DialogProc(const HWND hWnd, const UINT message, const WPARAM wParam, const LPARAM lParam)
{
	switch (message)
	{
	case WM_INITDIALOG:
	{
		HICON hIcon = LoadIcon(pThis->hInstance, MAKEINTRESOURCE(IDI_RAINCPPDXGI));
		SendMessage(hWnd, WM_SETICON, ICON_BIG, (LPARAM)hIcon);
		SendMessage(hWnd, WM_SETICON, ICON_SMALL, (LPARAM)hIcon);
		Gdiplus::GdiplusStartupInput startup;
		Gdiplus::GdiplusStartup(&pThis->GraphicsToken,&startup,nullptr);
		const BOOL dark = TRUE;
		DwmSetWindowAttribute(hWnd,20,&dark,sizeof(dark));
		const COLORREF title = RGB(24,53,101);
		DwmSetWindowAttribute(hWnd,35,&title,sizeof(title));
		for (HWND child=GetWindow(hWnd,GW_CHILD); child; child=GetWindow(child,GW_HWNDNEXT))
			SetWindowSubclass(child,Configure::Control,1,reinterpret_cast<DWORD_PTR>(pThis));

		SendMessage(GetDlgItem(hWnd, IDC_SLIDER), TBM_SETRANGE, TRUE, MAKELONG(5, 50));
		SendMessage(GetDlgItem(hWnd, IDC_SLIDER2), TBM_SETRANGE, TRUE, MAKELONG(-5, 5));
		SendMessage(GetDlgItem(hWnd, IDC_SLIDER_OPACITY), TBM_SETRANGE, TRUE, MAKELONG(10, 100));
		SendMessage(GetDlgItem(hWnd, IDC_SLIDER_SPEED), TBM_SETRANGE, TRUE, MAKELONG(10, 100));
		SendMessage(GetDlgItem(hWnd, IDC_SLIDER_SIZE), TBM_SETRANGE, TRUE, MAKELONG(10, 100));

		for (int i = 0; i < 5; ++i)
			SendDlgItemMessage(hWnd, IDC_MIX_SLIDER+i, TBM_SETRANGE, TRUE, MAKELONG(0, 100));

		HWND combo = GetDlgItem(hWnd, IDC_COMBO_SCENE);
		for (int i = 0; i < static_cast<int>(std::size(kSceneOrder)); ++i)
		{
			SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(SceneTypeName(kSceneOrder[i])));
		}
		pThis->WriteControls(hWnd);
		return TRUE;
	}
	case WM_HSCROLL:
	{
		const int index = GetDlgCtrlID(reinterpret_cast<HWND>(lParam)) - IDC_MIX_SLIDER;
		if (index >= 0 && index < 5)
		{
			// Keep the original ratios throughout a drag to avoid accumulated rounding.
			if (pThis->DragIndex != index)
			{
				pThis->DragStart = pThis->Current.StarColors;
				pThis->DragIndex = index;
			}
			const int value = static_cast<int>(SendDlgItemMessage(hWnd, IDC_MIX_SLIDER+index, TBM_GETPOS, 0, 0));
			auto& mix = pThis->Current.StarColors;
			mix = AllocateStars(pThis->DragStart, 100-value, index);
			mix[index] = value;
			pThis->UpdateStarMix(hWnd);
			DisplayWindow::Settings().StarColors = mix;
			if (LOWORD(wParam) == TB_ENDTRACK)
			{
				pThis->DragIndex = -1;
				SettingsManager::GetInstance()->WriteSettings(pThis->Current);
			}
			return TRUE;
		}
		pThis->ReadControls(hWnd);
		InvalidateRect(hWnd,nullptr,FALSE);
		DisplayWindow::Settings() = pThis->Current;
		if (LOWORD(wParam) == TB_ENDTRACK) pThis->PushToSubscribers();
		return TRUE;
	}
	case WM_MEASUREITEM:
		reinterpret_cast<MEASUREITEMSTRUCT*>(lParam)->itemHeight = 34;
		return TRUE;
	case WM_DRAWITEM:
		Configure::MenuItem(*reinterpret_cast<DRAWITEMSTRUCT*>(lParam),pThis->Scale);
		return TRUE;
	case WM_ERASEBKGND:
		return TRUE;
	case WM_PRINTCLIENT:
	case WM_PAINT:
	{
		PAINTSTRUCT ps{};
		HDC dc = message == WM_PRINTCLIENT ? reinterpret_cast<HDC>(wParam) : BeginPaint(hWnd,&ps);
		Configure::Background(hWnd,dc,pThis->Scale,pThis->Current);
		if (message==WM_PAINT) EndPaint(hWnd,&ps);
		return TRUE;
	}
	case WM_COMMAND:
	{
		const int controlId = LOWORD(wParam);
		const int note = HIWORD(wParam);
		if (controlId == IDCANCEL) SendMessage(hWnd,WM_CLOSE,0,0);
		else if (controlId == IDC_MIX_RESET && note == BN_CLICKED)
		{
			pThis->DragIndex = -1;
			pThis->Current.StarColors = DefaultStarMix;
			pThis->UpdateStarMix(hWnd);
			pThis->PushToSubscribers();
		}
		else if (controlId == IDC_BUTTON_SHOW_COLOR)
		{
			CHOOSECOLOR cc;
			static COLORREF acrCustClr[16];
			ZeroMemory(&cc, sizeof(cc));
			cc.lStructSize = sizeof(cc);
			cc.hwndOwner = hWnd;
			cc.lpCustColors = static_cast<LPDWORD>(acrCustClr);
			cc.rgbResult = pThis->Current.ParticleColor;
			cc.Flags = CC_FULLOPEN | CC_RGBINIT;
			if (ChooseColor(&cc) == TRUE)
			{
				pThis->Current.ParticleColor = cc.rgbResult;
				pThis->UpdateStarMix(hWnd);
				pThis->PushToSubscribers();
			}
		}
		else if (controlId == IDC_COMBO_SCENE && note == CBN_SELCHANGE)
		{
			pThis->ReadControls(hWnd);
			pThis->ShowStarMix(hWnd);
			pThis->PushToSubscribers();
		}
		else if (note == BN_CLICKED &&
			(controlId == IDC_CHECK_ALLOW_HIDE || controlId == IDC_CHECK_SIMPLE_SNOW ||
			 controlId == IDC_CHECK_PAUSE_IDLE || controlId == IDC_CHECK_PAUSE_FULLSCREEN ||
			 controlId == IDC_CHECK_WINDOW_SPLASH || controlId == IDC_CHECK_AUDIO ||
			 controlId == IDC_CHECK_MELT))
		{
			pThis->ReadControls(hWnd);
			pThis->PushToSubscribers();
		}
		return TRUE;
	}
	case WM_CLOSE:
		pThis->ReadControls(hWnd);
		pThis->PushToSubscribers();
		ShowWindow(hWnd, SW_HIDE);
		return TRUE;
	default:
		break;
	}
	return FALSE;
}

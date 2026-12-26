#include "OptionDialog.h"
#include "Resource.h"
#include "DisplayWindow.h"

OptionsDialog* OptionsDialog::pThis;
std::vector<CallBackWindow*> OptionsDialog::subscribers;

OptionsDialog::OptionsDialog(const HINSTANCE hInstance, const Setting& settings)
	: hInstance(hInstance), hDialog(nullptr), Current(settings)
{
	pThis = this;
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

void OptionsDialog::WriteControls(HWND hWnd) const
{
	SendMessage(GetDlgItem(hWnd, IDC_SLIDER), TBM_SETPOS, TRUE, Current.MaxParticles);
	SendMessage(GetDlgItem(hWnd, IDC_SLIDER2), TBM_SETPOS, TRUE, Current.WindSpeed);
	SendMessage(GetDlgItem(hWnd, IDC_SLIDER_OPACITY), TBM_SETPOS, TRUE, Current.Opacity);
	SendMessage(GetDlgItem(hWnd, IDC_SLIDER_SPEED), TBM_SETPOS, TRUE, Current.FallSpeed);
	SendMessage(GetDlgItem(hWnd, IDC_SLIDER_SIZE), TBM_SETPOS, TRUE, Current.ParticleSize);
	SendMessage(GetDlgItem(hWnd, IDC_COMBO_SCENE), CB_SETCURSEL, static_cast<WPARAM>(Current.Scene), 0);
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
	if (sel >= 0 && sel < kSceneTypeCount) Current.Scene = static_cast<SceneType>(sel);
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

		SendMessage(GetDlgItem(hWnd, IDC_SLIDER), TBM_SETRANGE, TRUE, MAKELONG(5, 50));
		SendMessage(GetDlgItem(hWnd, IDC_SLIDER2), TBM_SETRANGE, TRUE, MAKELONG(-5, 5));
		SendMessage(GetDlgItem(hWnd, IDC_SLIDER_OPACITY), TBM_SETRANGE, TRUE, MAKELONG(10, 100));
		SendMessage(GetDlgItem(hWnd, IDC_SLIDER_SPEED), TBM_SETRANGE, TRUE, MAKELONG(10, 100));
		SendMessage(GetDlgItem(hWnd, IDC_SLIDER_SIZE), TBM_SETRANGE, TRUE, MAKELONG(10, 100));

		HWND combo = GetDlgItem(hWnd, IDC_COMBO_SCENE);
		for (int i = 0; i < kSceneTypeCount; ++i)
		{
			SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(SceneTypeName(static_cast<SceneType>(i))));
		}
		pThis->WriteControls(hWnd);
		return TRUE;
	}
	case WM_HSCROLL:
		pThis->ReadControls(hWnd);
		pThis->PushToSubscribers();
		return TRUE;
	case WM_COMMAND:
	{
		const int controlId = LOWORD(wParam);
		const int note = HIWORD(wParam);
		if (controlId == IDC_BUTTON_SHOW_COLOR)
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
				pThis->PushToSubscribers();
			}
		}
		else if (controlId == IDC_COMBO_SCENE && note == CBN_SELCHANGE)
		{
			pThis->ReadControls(hWnd);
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

#pragma once

#include <windows.h>
#include <commctrl.h>
#include "CallBackWindow.h"
#include "SettingsManager.h"
#include <vector>

#pragma comment(lib, "comctl32.lib")

class OptionsDialog
{
public:
	OptionsDialog(HINSTANCE hInstance, const Setting& settings);
	~OptionsDialog();
	static void Unsubscribe(CallBackWindow* subscriber);
	static bool HandleKey(MSG& msg);
	static void SubscribeToChange(CallBackWindow* subscriber);
	bool Create();
	float UiScale() const { return Scale; }
	const Setting& Values() const { return Current; }
	void Show() const;
	void SyncFromSettings(const Setting& settings);
	static LRESULT CALLBACK DialogProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);

private:
	static std::vector<CallBackWindow*> subscribers;
	HINSTANCE hInstance;
	HWND hDialog;
	Setting Current;
	StarMix DragStart{};
	int DragIndex = -1;
	ULONG_PTR GraphicsToken = 0;
	float Scale = 1.f;
	void ShowStarMix(HWND hWnd);
	void UpdateStarMix(HWND hWnd) const;
	static OptionsDialog* pThis;

	void PushToSubscribers();
	void ReadControls(HWND hWnd);
	void WriteControls(HWND hWnd);
};

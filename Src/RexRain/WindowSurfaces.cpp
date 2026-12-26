#include "WindowSurfaces.h"
#include "AppControl.h"

#include <algorithm>

namespace
{
	struct EnumCtx
	{
		HWND overlay;
		RECT monitor;
		RECT scene;
		std::vector<SurfaceLedge>* out;
	};

	BOOL CALLBACK EnumLedges(HWND hwnd, LPARAM lp)
	{
		auto* ctx = reinterpret_cast<EnumCtx*>(lp);
		if (hwnd == ctx->overlay) return TRUE;
		if (!IsWindowVisible(hwnd) || IsIconic(hwnd)) return TRUE;

		wchar_t cls[64] = {};
		GetClassNameW(hwnd, cls, 64);
		if (wcscmp(cls, REXRAIN_WINDOW_CLASS) == 0) return TRUE;
		if (wcscmp(cls, L"Shell_TrayWnd") == 0 || wcscmp(cls, L"Shell_SecondaryTrayWnd") == 0) return TRUE;

		RECT wr{};
		if (!GetWindowRect(hwnd, &wr)) return TRUE;
		if (wr.right - wr.left < 40 || wr.bottom - wr.top < 40) return TRUE;

		RECT hit{};
		if (!IntersectRect(&hit, &wr, &ctx->monitor)) return TRUE;

		const float y = static_cast<float>(wr.top - ctx->monitor.top);
		if (y < static_cast<float>(ctx->scene.top) + 8.0f) return TRUE;
		if (y > static_cast<float>(ctx->scene.bottom) - 4.0f) return TRUE;

		SurfaceLedge ledge;
		ledge.left = static_cast<float>((std::max)(wr.left, ctx->monitor.left) - ctx->monitor.left);
		ledge.right = static_cast<float>((std::min)(wr.right, ctx->monitor.right) - ctx->monitor.left);
		ledge.y = y;
		if (ledge.right - ledge.left >= 24.0f)
		{
			ctx->out->push_back(ledge);
		}
		return TRUE;
	}
}

void CollectWindowLedges(HWND overlayHwnd, const RECT& monitorRect, const RECT& sceneRect, std::vector<SurfaceLedge>& out)
{
	out.clear();
	EnumCtx ctx{ overlayHwnd, monitorRect, sceneRect, &out };
	EnumWindows(EnumLedges, reinterpret_cast<LPARAM>(&ctx));
	std::sort(out.begin(), out.end(), [](const SurfaceLedge& a, const SurfaceLedge& b) { return a.y < b.y; });
}

bool IsMonitorCoveredByFullscreen(HWND overlayHwnd, const RECT& monitorRect)
{
	const HWND fg = GetForegroundWindow();
	if (!fg || fg == overlayHwnd) return false;
	RECT fgRect{};
	if (!GetWindowRect(fg, &fgRect)) return false;
	return fgRect.left <= monitorRect.left &&
		fgRect.top <= monitorRect.top &&
		fgRect.right >= monitorRect.right &&
		fgRect.bottom >= monitorRect.bottom;
}

bool IsUserIdle(const DWORD idleMs)
{
	LASTINPUTINFO info{};
	info.cbSize = sizeof(info);
	if (!GetLastInputInfo(&info)) return false;
	return (GetTickCount() - info.dwTime) >= idleMs;
}

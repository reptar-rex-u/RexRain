#pragma once

#include <windows.h>
#include <vector>

struct SurfaceLedge
{
	float left;
	float right;
	float y;
};

void CollectWindowLedges(HWND overlayHwnd, const RECT& monitorRect, const RECT& sceneRect, std::vector<SurfaceLedge>& out);
bool IsMonitorCoveredByFullscreen(HWND overlayHwnd, const RECT& monitorRect);
bool IsUserIdle(DWORD idleMs);

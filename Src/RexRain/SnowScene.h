#pragma once

#include "Scene.h"
#include "SnowFlake.h"
#include "WindowSurfaces.h"
#include <vector>

class SnowScene final : public AmbientScene
{
public:
	void Reset(DisplayData* data, const Setting& settings) override;
	void Update(float deltaSeconds, double clockTime, const Setting& settings, DisplayData* data) override;
	void Draw(ID2D1DeviceContext* dc, ID2D1DeviceContext3* dc3, DisplayData* data, const Setting& settings) override;

	void SetOverlayWindow(HWND hwnd, const RECT& monitorRect)
	{
		OverlayHwnd = hwnd;
		MonitorRect = monitorRect;
	}

private:
	HWND OverlayHwnd = nullptr;
	RECT MonitorRect{};
	std::vector<SnowFlake> Flakes;
	std::vector<SurfaceLedge> Ledges;
};

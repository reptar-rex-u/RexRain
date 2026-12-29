#pragma once

#include "Scene.h"
#include "RainDrop.h"
#include "WindowSurfaces.h"
#include <vector>

class RainScene final : public AmbientScene
{
public:
	explicit RainScene(SceneType kind) : Kind(kind) {}

	void Reset(DisplayData* data, const Setting& settings) override;
	void Update(float deltaSeconds, double clockTime, const Setting& settings, DisplayData* data) override;
	void Draw(ID2D1DeviceContext* dc, ID2D1DeviceContext3* dc3, DisplayData* data, const Setting& settings) override;

	void SetOverlayWindow(HWND hwnd, const RECT& monitorRect)
	{
		OverlayHwnd = hwnd;
		MonitorRect = monitorRect;
	}

private:
	SceneType Kind;
	HWND OverlayHwnd = nullptr;
	RECT MonitorRect{};
	std::vector<RainDrop> Drops;
	std::vector<RainDrop> Pool;
	std::vector<SurfaceLedge> Ledges;
	float MistPhase = 0.0f;
	float Lightning = 0.0f;
	Microsoft::WRL::ComPtr<ID2D1RadialGradientBrush> Spectrum;
	float RainbowAlpha = 0.0f;
	float Sheen = 0.0f;
	float StrikeX = 0;

	void SpawnDrop(DisplayData* data, const Setting& settings);
	RainDrop TakeDrop(DisplayData* data, const Setting& settings);
};

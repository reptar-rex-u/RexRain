#pragma once

#include <d2d1_3.h>
#include "SettingsManager.h"

class DisplayData;

class AmbientScene
{
public:
	virtual ~AmbientScene() = default;
	virtual void Reset(DisplayData* data, const Setting& settings) = 0;
	virtual void Update(float deltaSeconds, double clockTime, const Setting& settings, DisplayData* data) = 0;
	virtual void Draw(ID2D1DeviceContext* dc, ID2D1DeviceContext3* dc3, DisplayData* data, const Setting& settings) = 0;
	virtual void OnSceneBoundsChanged(DisplayData* data, const Setting& settings) { Reset(data, settings); }
};

AmbientScene* CreateScene(SceneType type);

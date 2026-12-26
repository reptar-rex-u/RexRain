#pragma once
#include "SettingsManager.h"

class CallBackWindow
{
public:
	virtual ~CallBackWindow() = default;
	virtual void OnSettingsChanged() = 0;
};

#pragma once

#include "SettingsManager.h"
#include <atomic>
#include <mutex>

struct WeatherSnapshot
{
	bool valid = false;
	int weatherCode = 0;
	float windKmh = 0.0f;
	SceneType suggestedScene = SceneType::Rain;
	int suggestedWind = 0;
};

class WeatherClient
{
public:
	static WeatherClient& Get();
	void Tick();
	WeatherSnapshot Latest() const
	{
		std::lock_guard<std::mutex> lock(snapshotMutex);
		return snapshot;
	}

private:
	WeatherClient() = default;
	WeatherSnapshot snapshot;
	unsigned long long lastFetchMs = 0;
	std::atomic<bool> fetching{false};
	mutable std::mutex snapshotMutex;
	bool FetchOnce();
};

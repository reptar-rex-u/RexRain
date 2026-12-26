#include "SnowScene.h"
#include "DisplayData.h"
#include "AudioMeter.h"
#include <algorithm>

void SnowScene::Reset(DisplayData* data, const Setting& settings)
{
	Flakes.clear();
	data->ClearSnowAccumulation();
	const int target = settings.MaxParticles * SnowFlake::SNOW_FLAKE_MULTIPLIER;
	Flakes.reserve(target);
	for (int i = 0; i < target; ++i) Flakes.emplace_back(data);
}

void SnowScene::Update(const float deltaSeconds, const double clockTime, const Setting& settings, DisplayData* data)
{
	if (settings.WindowSplash && OverlayHwnd)
	{
		CollectWindowLedges(OverlayHwnd, MonitorRect, data->SceneRect, Ledges);
	}
	else Ledges.clear();

	int intensity = settings.MaxParticles;
	if (settings.AudioReactive) intensity = (std::max)(5, static_cast<int>(intensity * (0.6f + AudioMeter::Get().Level())));
	const int target = intensity * SnowFlake::SNOW_FLAKE_MULTIPLIER;
	while (static_cast<int>(Flakes.size()) < target) Flakes.emplace_back(data);
	while (static_cast<int>(Flakes.size()) > target && !Flakes.empty()) Flakes.pop_back();

	const float speed = settings.FallSpeed / 50.0f;
	const float size = settings.ParticleSize / 50.0f;
	const float wind = static_cast<float>(settings.WindSpeed);
	const float noiseTime = SnowFlake::ComputeNoiseTime(clockTime);
	for (auto& flake : Flakes)
	{
		flake.Configure(speed, size, wind, settings.WindowSplash ? &Ledges : nullptr);
		flake.UpdatePosition(deltaSeconds, noiseTime);
	}

	if (data->SimpleSnowHeap) SnowFlake::SmoothSnowHeap(data, deltaSeconds, wind);
	else SnowFlake::SettleSnow(data, deltaSeconds, wind);

	if (settings.MeltSnow) SnowFlake::MeltSnow(data, deltaSeconds);
}

void SnowScene::Draw(ID2D1DeviceContext* dc, ID2D1DeviceContext3* dc3, DisplayData* data, const Setting& settings)
{
	ID2D1SolidColorBrush* brush = data->DropColorBrush.Get();
	const float old = brush->GetOpacity();
	brush->SetOpacity(settings.Opacity / 100.0f);
	SnowFlake::DrawFallingFlakes(dc3, Flakes, data);
	if (!Flakes.empty())
	{
		if (data->SimpleSnowHeap) SnowFlake::DrawSettledSnowSimple(dc, data);
		else SnowFlake::DrawSettledSnow(dc, data);
	}
	brush->SetOpacity(old);
}

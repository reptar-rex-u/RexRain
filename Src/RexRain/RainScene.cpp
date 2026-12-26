#include "RainScene.h"
#include "DisplayData.h"
#include "AudioMeter.h"
#include "RandomGenerator.h"
#include <algorithm>
#include <cmath>

void RainScene::Reset(DisplayData* data, const Setting& settings)
{
	Drops.clear();
	Pool.clear();
	MistPhase = 0;
	Lightning = 0;
	RainbowAlpha = Kind == SceneType::Rainbow ? 0.0f : 0.0f;
	Sheen = 0;
	const int target = settings.MaxParticles * RainDrop::RAIN_DROP_MULTIPLIER;
	Drops.reserve(target);
	for (int i = 0; i < target; ++i) SpawnDrop(data, settings);
}

RainDrop RainScene::TakeDrop(DisplayData* data, const Setting& settings)
{
	RainDrop drop = Pool.empty() ? RainDrop(settings.WindSpeed, data) : std::move(Pool.back());
	if (!Pool.empty()) Pool.pop_back();
	const float speed = settings.FallSpeed / 50.0f;
	const float size = settings.ParticleSize / 50.0f;
	float opacity = settings.Opacity / 100.0f;
	if (settings.AudioReactive) opacity *= 0.55f + AudioMeter::Get().Level() * 0.7f;
	const int layer = RandomGenerator::GetInstance().GenerateInt(0, 2);
	const bool drizzle = Kind == SceneType::Drizzle;
	const bool hail = Kind == SceneType::Hail || (Kind == SceneType::Sleet && RandomGenerator::GetInstance().GenerateInt(0, 100) < 35);
	drop.Configure(speed, size, opacity, layer, drizzle, hail, settings.WindowSplash ? &Ledges : nullptr);
	drop.Reset(settings.WindSpeed, data);
	return drop;
}

void RainScene::SpawnDrop(DisplayData* data, const Setting& settings)
{
	Drops.push_back(TakeDrop(data, settings));
}

void RainScene::Update(const float deltaSeconds, const double clockTime, const Setting& settings, DisplayData* data)
{
	LastClock = clockTime;
	if (settings.WindowSplash && OverlayHwnd)
	{
		CollectWindowLedges(OverlayHwnd, MonitorRect, data->SceneRect, Ledges);
	}
	else
	{
		Ledges.clear();
	}

	int falling = 0;
	for (size_t i = 0; i < Drops.size();)
	{
		Drops[i].UpdatePosition(deltaSeconds);
		if (Drops[i].IsReadyForErase())
		{
			Pool.push_back(std::move(Drops[i]));
			if (i + 1 != Drops.size()) Drops[i] = std::move(Drops.back());
			Drops.pop_back();
		}
		else
		{
			if (!Drops[i].DidTouchGround()) ++falling;
			++i;
		}
	}

	int intensity = settings.MaxParticles;
	if (Kind == SceneType::Storm || Kind == SceneType::Thunderstorm) intensity = (std::min)(50, intensity + 10);
	if (Kind == SceneType::Drizzle) intensity = (std::max)(5, intensity / 2);
	if (settings.AudioReactive) intensity = (std::max)(5, static_cast<int>(intensity * (0.6f + AudioMeter::Get().Level())));

	const int target = intensity * RainDrop::RAIN_DROP_MULTIPLIER;
	while (falling < target)
	{
		SpawnDrop(data, settings);
		++falling;
	}
	while (falling > target && !Drops.empty())
	{
		Pool.push_back(std::move(Drops.back()));
		Drops.pop_back();
		--falling;
	}

	MistPhase += deltaSeconds * 0.15f;
	Sheen = (std::min)(1.0f, Sheen + deltaSeconds * 0.08f);
	if (Kind == SceneType::Rainbow) RainbowAlpha = (std::min)(0.55f, RainbowAlpha + deltaSeconds * 0.12f);

	if (Kind == SceneType::Storm || Kind == SceneType::Thunderstorm)
	{
		if (Lightning > 0) Lightning = (std::max)(0.0f, Lightning - deltaSeconds * 3.5f);
		else if (RandomGenerator::GetInstance().GenerateFloat(0, 1) < deltaSeconds * (Kind == SceneType::Thunderstorm ? 0.18f : 0.06f))
		{
			Lightning = 1.0f;
		}
	}
}

void RainScene::Draw(ID2D1DeviceContext* dc, ID2D1DeviceContext3*, DisplayData* data, const Setting& settings)
{
	if (Lightning > 0.05f)
	{
		Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> flash;
		dc->CreateSolidColorBrush(D2D1::ColorF(0.85f, 0.9f, 1.0f, Lightning * 0.28f), flash.GetAddressOf());
		dc->FillRectangle(D2D1::RectF(
			static_cast<float>(data->SceneRect.left),
			static_cast<float>(data->SceneRect.top),
			static_cast<float>(data->SceneRect.right),
			static_cast<float>(data->SceneRect.bottom)), flash.Get());
	}

	if (Sheen > 0.05f)
	{
		Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> sheen;
		const float a = 0.08f * Sheen * (settings.Opacity / 100.0f);
		dc->CreateSolidColorBrush(D2D1::ColorF(0.7f, 0.78f, 0.85f, a), sheen.GetAddressOf());
		const float bottom = static_cast<float>(data->SceneRect.bottom);
		dc->FillRectangle(D2D1::RectF(
			static_cast<float>(data->SceneRect.left),
			bottom - 18.0f * data->ScaleFactor,
			static_cast<float>(data->SceneRect.right),
			bottom), sheen.Get());
	}

	if (Kind == SceneType::Drizzle || Kind == SceneType::Storm || Kind == SceneType::Thunderstorm)
	{
		Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> mist;
		dc->CreateSolidColorBrush(D2D1::ColorF(0.75f, 0.8f, 0.85f, 0.06f * settings.Opacity / 100.0f), mist.GetAddressOf());
		for (int i = 0; i < 4; ++i)
		{
			const float y = data->SceneRect.bottom - (30.0f + i * 22.0f) * data->ScaleFactor;
			const float x = data->SceneRect.left + std::fmod(MistPhase * 40.0f + i * 90.0f, static_cast<float>(data->Width));
			dc->FillEllipse(D2D1::Ellipse(D2D1::Point2F(x, y), 140.0f * data->ScaleFactor, 18.0f * data->ScaleFactor), mist.Get());
		}
	}

	for (const auto& drop : Drops) drop.Draw(dc);

	if (Kind == SceneType::Rainbow && RainbowAlpha > 0.01f)
	{
		const float cx = (data->SceneRect.left + data->SceneRect.right) * 0.5f;
		const float cy = static_cast<float>(data->SceneRect.bottom) + 40.0f;
		const float colors[][3] = {
			{0.9f,0.2f,0.2f},{0.95f,0.55f,0.15f},{0.95f,0.9f,0.2f},
			{0.3f,0.75f,0.3f},{0.25f,0.45f,0.9f},{0.45f,0.25f,0.75f}
		};
		for (int i = 0; i < 6; ++i)
		{
			Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> b;
			dc->CreateSolidColorBrush(D2D1::ColorF(colors[i][0], colors[i][1], colors[i][2], RainbowAlpha * 0.35f), b.GetAddressOf());
			const float r = (220.0f + i * 10.0f) * data->ScaleFactor;
			dc->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), r, r * 0.55f), b.Get(), 6.0f * data->ScaleFactor);
		}
	}
}

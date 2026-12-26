#include "AmbientScenes.h"
#include "DisplayData.h"
#include "RandomGenerator.h"
#include "AudioMeter.h"
#include "WeatherClient.h"
#include "FastNoiseLite.h"

#include <algorithm>
#include <cmath>
#include <dwrite.h>

#pragma comment(lib, "dwrite.lib")

namespace
{
	float SpeedOf(const Setting& s) { return s.FallSpeed / 50.0f; }
	float SizeOf(const Setting& s) { return s.ParticleSize / 50.0f; }
	float OpacityOf(const Setting& s)
	{
		float o = s.Opacity / 100.0f;
		if (s.AudioReactive) o *= 0.5f + AudioMeter::Get().Level() * 0.8f;
		return (std::min)(1.0f, o);
	}

	Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> MakeBrush(ID2D1DeviceContext* dc, COLORREF c, float a)
	{
		Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> b;
		dc->CreateSolidColorBrush(D2D1::ColorF(GetRValue(c) / 255.0f, GetGValue(c) / 255.0f, GetBValue(c) / 255.0f, a), b.GetAddressOf());
		return b;
	}
}

int ParticleScene::TargetCount(const Setting& settings, DisplayData* data) const
{
	int base = settings.MaxParticles;
	if (settings.AudioReactive) base = (std::max)(5, static_cast<int>(base * (0.55f + AudioMeter::Get().Level())));
	switch (Kind)
	{
	case SceneType::Fog: return 8;
	case SceneType::Aurora: return 5;
	case SceneType::FilmGrain: return 1;
	case SceneType::LavaLamp: return 7;
	case SceneType::Ink: return 10;
	case SceneType::Butterflies: return (std::max)(4, base / 4);
	case SceneType::Fireflies: return base * 2;
	case SceneType::Stars: return base * 4;
	case SceneType::Constellations: return base * 3;
	case SceneType::Bokeh: return base;
	case SceneType::Pollen: return base * 3;
	case SceneType::Matrix: return base * 3;
	case SceneType::Confetti: return base * 4;
	case SceneType::Wind: return base * 3;
	case SceneType::Leaves: return base * 2;
	case SceneType::Blossoms: return base * 3;
	default: return base * 2;
	}
	(void)data;
}

void ParticleScene::Spawn(Particle& p, DisplayData* data, const Setting& settings, const bool anywhere)
{
	auto& rng = RandomGenerator::GetInstance();
	p.Size = rng.GenerateFloat(1.5f, 4.0f) * data->ScaleFactor * SizeOf(settings);
	p.Rot = rng.GenerateFloat(0, 6.28f);
	p.RotSpeed = rng.GenerateFloat(-2.5f, 2.5f);
	p.Phase = rng.GenerateFloat(0, 6.28f);
	p.Life = p.MaxLife = rng.GenerateFloat(4.0f, 12.0f);
	p.Glyph = rng.GenerateInt(0, 25);
	p.Tint = settings.ParticleColor;
	p.Pos.x = rng.GenerateFloat(static_cast<float>(data->SceneRect.left), static_cast<float>(data->SceneRect.right));
	p.Pos.y = anywhere
		? rng.GenerateFloat(static_cast<float>(data->SceneRect.top), static_cast<float>(data->SceneRect.bottom))
		: static_cast<float>(data->SceneRect.top) - rng.GenerateFloat(0, 80);

	const float wind = settings.WindSpeed * 20.0f * data->ScaleFactor;
	const float spd = SpeedOf(settings);

	switch (Kind)
	{
	case SceneType::Leaves:
		p.Size = rng.GenerateFloat(6, 12) * data->ScaleFactor * SizeOf(settings);
		p.Vel = Vector2(wind * 0.4f + rng.GenerateFloat(-20, 20), rng.GenerateFloat(40, 90) * spd);
		p.Tint = rng.GenerateInt(0, 1) ? 0x002A6AD4 : 0x001E8CFF;
		break;
	case SceneType::Blossoms:
		p.Size = rng.GenerateFloat(4, 8) * data->ScaleFactor * SizeOf(settings);
		p.Vel = Vector2(wind * 0.3f + rng.GenerateFloat(-15, 15), rng.GenerateFloat(25, 55) * spd);
		p.Tint = 0x00C8B0FF;
		break;
	case SceneType::Fireflies:
		p.Size = rng.GenerateFloat(2, 4) * data->ScaleFactor * SizeOf(settings);
		p.Vel = Vector2(rng.GenerateFloat(-18, 18), rng.GenerateFloat(-12, 12));
		p.Tint = 0x0040F0C8;
		p.Life = p.MaxLife = rng.GenerateFloat(2, 5);
		break;
	case SceneType::Pollen:
		p.Size = rng.GenerateFloat(1, 2.2f) * data->ScaleFactor * SizeOf(settings);
		p.Vel = Vector2(rng.GenerateFloat(-8, 8) + wind * 0.1f, rng.GenerateFloat(-6, 10) * spd);
		break;
	case SceneType::Butterflies:
		p.Size = rng.GenerateFloat(8, 14) * data->ScaleFactor * SizeOf(settings);
		p.Vel = Vector2(rng.GenerateFloat(-30, 30), rng.GenerateFloat(-20, 20));
		p.Tint = rng.GenerateInt(0, 1) ? 0x0030A0FF : 0x00E080FF;
		break;
	case SceneType::Stars:
		p.Size = rng.GenerateFloat(0.8f, 2.2f) * data->ScaleFactor;
		p.Vel = Vector2(rng.GenerateFloat(-4, 4), rng.GenerateFloat(-2, 2));
		p.Life = p.MaxLife = 999;
		break;
	case SceneType::Bokeh:
		p.Size = rng.GenerateFloat(18, 48) * data->ScaleFactor * SizeOf(settings);
		p.Vel = Vector2(rng.GenerateFloat(-12, 12), rng.GenerateFloat(-8, 8));
		break;
	case SceneType::Matrix:
		p.Size = 12.0f * data->ScaleFactor * SizeOf(settings);
		p.Vel = Vector2(0, rng.GenerateFloat(80, 180) * spd);
		p.Tint = 0x0040FF70;
		break;
	case SceneType::Confetti:
		p.Size = rng.GenerateFloat(4, 8) * data->ScaleFactor;
		p.Vel = Vector2(rng.GenerateFloat(-40, 40), rng.GenerateFloat(60, 140) * spd);
		p.Tint = RGB(rng.GenerateInt(80, 255), rng.GenerateInt(80, 255), rng.GenerateInt(80, 255));
		break;
	case SceneType::Wind:
		p.Size = rng.GenerateFloat(2, 5) * data->ScaleFactor * SizeOf(settings);
		p.Pos.x = wind >= 0 ? static_cast<float>(data->SceneRect.left) - 10 : static_cast<float>(data->SceneRect.right) + 10;
		p.Pos.y = rng.GenerateFloat(static_cast<float>(data->SceneRect.top), static_cast<float>(data->SceneRect.bottom));
		p.Vel = Vector2((wind == 0 ? 80.0f : wind * 30.0f) * spd, rng.GenerateFloat(-10, 10));
		break;
	case SceneType::Constellations:
		p.Size = rng.GenerateFloat(1.2f, 2.4f) * data->ScaleFactor;
		p.Vel = Vector2(rng.GenerateFloat(-6, 6), rng.GenerateFloat(-6, 6));
		p.Life = 999;
		break;
	default:
		p.Vel = Vector2(wind * 0.2f, rng.GenerateFloat(20, 50) * spd);
		break;
	}
}

void ParticleScene::Reset(DisplayData* data, const Setting& settings)
{
	Particles.clear();
	Blobs.clear();
	Heap.assign((std::max)(1, data->Width / 8), 0.0f);
	Time = 0;
	ConfettiBurst = Kind == SceneType::Confetti ? 6.0f : 0.0f;

	if (Kind == SceneType::FirefliesRain)
	{
		RainLayer = std::make_unique<RainScene>(SceneType::Rain);
		RainLayer->Reset(data, settings);
	}

	const int n = TargetCount(settings, data);
	Particles.resize(n);
	for (auto& p : Particles) Spawn(p, data, settings, true);

	if (Kind == SceneType::Fog || Kind == SceneType::Aurora || Kind == SceneType::LavaLamp || Kind == SceneType::Ink)
	{
		const int blobs = Kind == SceneType::LavaLamp ? 7 : (Kind == SceneType::Ink ? 8 : 6);
		Blobs.resize(blobs);
		for (int i = 0; i < blobs; ++i)
		{
			Blobs[i].Pos.x = RandomGenerator::GetInstance().GenerateFloat(static_cast<float>(data->SceneRect.left), static_cast<float>(data->SceneRect.right));
			Blobs[i].Pos.y = RandomGenerator::GetInstance().GenerateFloat(static_cast<float>(data->SceneRect.top), static_cast<float>(data->SceneRect.bottom));
			Blobs[i].Radius = RandomGenerator::GetInstance().GenerateFloat(40, 120) * data->ScaleFactor;
			Blobs[i].Phase = RandomGenerator::GetInstance().GenerateFloat(0, 6.28f);
			Blobs[i].Speed = RandomGenerator::GetInstance().GenerateFloat(8, 24);
		}
	}
}

void ParticleScene::Update(const float dt, const double clockTime, const Setting& settings, DisplayData* data)
{
	Time += dt;
	if (RainLayer) RainLayer->Update(dt, clockTime, settings, data);

	const int target = TargetCount(settings, data);
	while (static_cast<int>(Particles.size()) < target)
	{
		Particle p;
		Spawn(p, data, settings, true);
		Particles.push_back(p);
	}
	while (static_cast<int>(Particles.size()) > target && !Particles.empty()) Particles.pop_back();

	if (Kind == SceneType::Confetti)
	{
		ConfettiBurst -= dt;
	}

	for (auto& p : Particles)
	{
		p.Phase += dt;
		p.Rot += p.RotSpeed * dt;
		p.Life -= dt;

		if (Kind == SceneType::Fireflies || Kind == SceneType::Butterflies)
		{
			p.Vel.x += std::sin(p.Phase * 1.7f) * 20.0f * dt;
			p.Vel.y += std::cos(p.Phase * 1.3f) * 16.0f * dt;
			p.Vel.x *= (1.0f - 0.8f * dt);
			p.Vel.y *= (1.0f - 0.8f * dt);
		}
		if (Kind == SceneType::Leaves || Kind == SceneType::Blossoms)
		{
			p.Vel.x += std::sin(p.Phase * 2.0f) * 30.0f * dt;
		}

		p.Pos.x += p.Vel.x * dt;
		p.Pos.y += p.Vel.y * dt;

		const bool off =
			p.Pos.y > data->SceneRect.bottom + 20 ||
			p.Pos.y < data->SceneRect.top - 40 ||
			p.Pos.x < data->SceneRect.left - 40 ||
			p.Pos.x > data->SceneRect.right + 40 ||
			p.Life <= 0;

		if (off)
		{
			if (Kind == SceneType::Leaves || Kind == SceneType::Blossoms || Kind == SceneType::Confetti)
			{
				if (!Heap.empty() && p.Pos.y > data->SceneRect.bottom - 4)
				{
					int col = static_cast<int>((p.Pos.x - data->SceneRect.left) / 8);
					if (col < 0) col = 0;
					if (col >= static_cast<int>(Heap.size())) col = static_cast<int>(Heap.size()) - 1;
					Heap[col] = (std::min)(Heap[col] + p.Size * 0.35f, data->Height * 0.12f);
				}
			}
			if (Kind == SceneType::Confetti && ConfettiBurst <= 0)
			{
				p.Life = 0;
				p.Pos.y = static_cast<float>(data->SceneRect.bottom) + 100;
			}
			else
			{
				Spawn(p, data, settings, Kind == SceneType::Fireflies || Kind == SceneType::Stars || Kind == SceneType::Bokeh || Kind == SceneType::Pollen || Kind == SceneType::Butterflies || Kind == SceneType::Constellations);
			}
		}
	}

	for (auto& b : Blobs)
	{
		b.Phase += dt * 0.4f;
		if (Kind == SceneType::LavaLamp)
		{
			b.Pos.y -= b.Speed * dt * SpeedOf(settings);
			b.Pos.x += std::sin(b.Phase) * 12.0f * dt;
			if (b.Pos.y < data->SceneRect.top - b.Radius) b.Pos.y = static_cast<float>(data->SceneRect.bottom) + b.Radius;
		}
		else if (Kind == SceneType::Ink)
		{
			b.Radius += 8.0f * dt;
			if (b.Radius > 160.0f * data->ScaleFactor)
			{
				b.Radius = 8.0f;
				b.Pos.x = RandomGenerator::GetInstance().GenerateFloat(static_cast<float>(data->SceneRect.left), static_cast<float>(data->SceneRect.right));
				b.Pos.y = RandomGenerator::GetInstance().GenerateFloat(static_cast<float>(data->SceneRect.top), static_cast<float>(data->SceneRect.bottom));
			}
		}
		else
		{
			b.Pos.x += std::sin(b.Phase) * b.Speed * dt * 4.0f;
			if (b.Pos.x < data->SceneRect.left - b.Radius) b.Pos.x = static_cast<float>(data->SceneRect.right) + b.Radius;
			if (b.Pos.x > data->SceneRect.right + b.Radius) b.Pos.x = static_cast<float>(data->SceneRect.left) - b.Radius;
		}
	}

	if (!Heap.empty() && (Kind == SceneType::Leaves || Kind == SceneType::Blossoms))
	{
		for (float& h : Heap) h = (std::max)(0.0f, h - dt * 1.5f);
	}
}

void ParticleScene::Draw(ID2D1DeviceContext* dc, ID2D1DeviceContext3* dc3, DisplayData* data, const Setting& settings)
{
	const float opacity = OpacityOf(settings);

	if (Kind == SceneType::Fog)
	{
		for (const auto& b : Blobs)
		{
			auto brush = MakeBrush(dc, settings.ParticleColor, 0.07f * opacity);
			dc->FillEllipse(D2D1::Ellipse(b.Pos.ToD2DPoint(), b.Radius * 1.8f, b.Radius * 0.45f), brush.Get());
		}
		return;
	}

	if (Kind == SceneType::Aurora)
	{
		for (size_t i = 0; i < Blobs.size(); ++i)
		{
			const float hueShift = static_cast<float>(i) * 0.15f;
			auto brush = MakeBrush(dc, i % 2 ? 0x00A0FF60 : 0x00FF80C0, 0.10f * opacity);
			const float y = data->SceneRect.top + 40.0f + std::sin(Time * 0.3f + i) * 18.0f;
			dc->FillEllipse(D2D1::Ellipse(D2D1::Point2F(Blobs[i].Pos.x, y), Blobs[i].Radius * 2.2f, 28.0f * data->ScaleFactor), brush.Get());
			(void)hueShift;
		}
		return;
	}

	if (Kind == SceneType::LavaLamp)
	{
		for (const auto& b : Blobs)
		{
			auto brush = MakeBrush(dc, 0x002060FF, 0.28f * opacity);
			dc->FillEllipse(D2D1::Ellipse(b.Pos.ToD2DPoint(), b.Radius * 0.45f, b.Radius * 0.7f), brush.Get());
		}
		return;
	}

	if (Kind == SceneType::Ink)
	{
		for (const auto& b : Blobs)
		{
			const float a = (std::max)(0.0f, 0.18f * (1.0f - b.Radius / (160.0f * data->ScaleFactor))) * opacity;
			auto brush = MakeBrush(dc, settings.ParticleColor, a);
			dc->FillEllipse(D2D1::Ellipse(b.Pos.ToD2DPoint(), b.Radius, b.Radius * 0.8f), brush.Get());
		}
		return;
	}

	if (Kind == SceneType::FilmGrain)
	{
		auto brush = MakeBrush(dc, settings.ParticleColor, 0.08f * opacity);
		for (int i = 0; i < 80; ++i)
		{
			const float x = RandomGenerator::GetInstance().GenerateFloat(static_cast<float>(data->SceneRect.left), static_cast<float>(data->SceneRect.right));
			const float y = RandomGenerator::GetInstance().GenerateFloat(static_cast<float>(data->SceneRect.top), static_cast<float>(data->SceneRect.bottom));
			dc->FillRectangle(D2D1::RectF(x, y, x + 1.5f, y + 1.5f), brush.Get());
		}
		auto line = MakeBrush(dc, 0x00000000, 0.05f * opacity);
		for (int y = data->SceneRect.top; y < data->SceneRect.bottom; y += 4)
		{
			dc->DrawLine(D2D1::Point2F(static_cast<float>(data->SceneRect.left), static_cast<float>(y)),
				D2D1::Point2F(static_cast<float>(data->SceneRect.right), static_cast<float>(y)), line.Get(), 1.0f);
		}
		return;
	}

	if (Kind == SceneType::Matrix)
	{
		static IDWriteFactory* writeFactory = nullptr;
		static IDWriteTextFormat* format = nullptr;
		if (!writeFactory)
		{
			DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), reinterpret_cast<IUnknown**>(&writeFactory));
			if (writeFactory)
			{
				writeFactory->CreateTextFormat(L"Consolas", nullptr, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL,
					DWRITE_FONT_STRETCH_NORMAL, 14.0f, L"en-us", &format);
			}
		}
		auto brush = MakeBrush(dc, 0x0040FF70, 0.7f * opacity);
		for (const auto& p : Particles)
		{
			wchar_t ch[2] = { static_cast<wchar_t>(L'0' + (p.Glyph % 10)), 0 };
			if (format)
			{
				dc->DrawText(ch, 1, format, D2D1::RectF(p.Pos.x, p.Pos.y, p.Pos.x + 16, p.Pos.y + 18), brush.Get());
			}
		}
		return;
	}

	if (Kind == SceneType::Constellations)
	{
		auto line = MakeBrush(dc, settings.ParticleColor, 0.18f * opacity);
		for (size_t i = 0; i < Particles.size(); ++i)
		{
			for (size_t j = i + 1; j < Particles.size(); ++j)
			{
				const float dx = Particles[i].Pos.x - Particles[j].Pos.x;
				const float dy = Particles[i].Pos.y - Particles[j].Pos.y;
				if (dx * dx + dy * dy < 90.0f * 90.0f)
				{
					dc->DrawLine(Particles[i].Pos.ToD2DPoint(), Particles[j].Pos.ToD2DPoint(), line.Get(), 1.0f);
				}
			}
		}
	}

	if (RainLayer) RainLayer->Draw(dc, dc3, data, settings);

	for (const auto& p : Particles)
	{
		float a = opacity;
		if (Kind == SceneType::Fireflies || Kind == SceneType::FirefliesRain)
		{
			a *= 0.25f + 0.75f * (0.5f + 0.5f * std::sin(p.Phase * 3.0f));
		}
		if (Kind == SceneType::Bokeh) a *= 0.18f;
		auto brush = MakeBrush(dc, p.Tint, a);

		if (Kind == SceneType::Leaves || Kind == SceneType::Blossoms || Kind == SceneType::Confetti)
		{
			dc->SetTransform(D2D1::Matrix3x2F::Rotation(p.Rot * 57.3f, p.Pos.ToD2DPoint()));
			dc->FillEllipse(D2D1::Ellipse(p.Pos.ToD2DPoint(), p.Size, p.Size * 0.45f), brush.Get());
			dc->SetTransform(D2D1::Matrix3x2F::Identity());
		}
		else if (Kind == SceneType::Butterflies)
		{
			const float flap = 0.4f + 0.6f * std::fabs(std::sin(p.Phase * 8.0f));
			dc->FillEllipse(D2D1::Ellipse(D2D1::Point2F(p.Pos.x - p.Size * 0.4f, p.Pos.y), p.Size * flap, p.Size * 0.5f), brush.Get());
			dc->FillEllipse(D2D1::Ellipse(D2D1::Point2F(p.Pos.x + p.Size * 0.4f, p.Pos.y), p.Size * flap, p.Size * 0.5f), brush.Get());
		}
		else if (Kind == SceneType::Wind)
		{
			dc->DrawLine(D2D1::Point2F(p.Pos.x, p.Pos.y), D2D1::Point2F(p.Pos.x - p.Vel.x * 0.08f, p.Pos.y), brush.Get(), p.Size * 0.4f);
		}
		else
		{
			dc->FillEllipse(D2D1::Ellipse(p.Pos.ToD2DPoint(), p.Size, p.Size), brush.Get());
		}
	}

	if (!Heap.empty() && (Kind == SceneType::Leaves || Kind == SceneType::Blossoms || Kind == SceneType::Confetti))
	{
		auto brush = MakeBrush(dc, Kind == SceneType::Blossoms ? 0x00C8B0FF : 0x002A6AD4, 0.55f * opacity);
		const float bottom = static_cast<float>(data->SceneRect.bottom);
		for (size_t i = 0; i < Heap.size(); ++i)
		{
			if (Heap[i] <= 0.5f) continue;
			const float x = data->SceneRect.left + static_cast<float>(i * 8);
			dc->FillRectangle(D2D1::RectF(x, bottom - Heap[i], x + 8, bottom), brush.Get());
		}
	}

	if (Kind == SceneType::Holiday)
	{
		// drawn via composite
	}
}

void CompositeScene::SetOverlayWindow(HWND hwnd, const RECT& monitorRect)
{
	OverlayHwnd = hwnd;
	MonitorRect = monitorRect;
	if (auto* rain = dynamic_cast<RainScene*>(Inner.get())) rain->SetOverlayWindow(hwnd, monitorRect);
	if (auto* snow = dynamic_cast<SnowScene*>(Inner.get())) snow->SetOverlayWindow(hwnd, monitorRect);
}

void CompositeScene::EnsureInner(SceneType type, DisplayData* data, const Setting& settings)
{
	if (Inner && Active == type) return;
	Active = type;
	Inner.reset(CreateScene(type));
	if (auto* rain = dynamic_cast<RainScene*>(Inner.get())) rain->SetOverlayWindow(OverlayHwnd, MonitorRect);
	if (auto* snow = dynamic_cast<SnowScene*>(Inner.get())) snow->SetOverlayWindow(OverlayHwnd, MonitorRect);
	if (Inner) Inner->Reset(data, settings);
}

void CompositeScene::Reset(DisplayData* data, const Setting& settings)
{
	SceneType resolved = Requested;
	if (Requested == SceneType::FollowWeather)
	{
		WeatherClient::Get().Tick();
		resolved = WeatherClient::Get().Latest().valid ? WeatherClient::Get().Latest().suggestedScene : SceneType::Rain;
	}
	else
	{
		resolved = ResolveAutoScene(Requested);
	}
	if (Requested == SceneType::Holiday)
	{
		SYSTEMTIME st{};
		GetLocalTime(&st);
		if (st.wMonth == 12) resolved = SceneType::Snow;
	}
	EnsureInner(resolved, data, settings);
}

void CompositeScene::Update(float deltaSeconds, double clockTime, const Setting& settings, DisplayData* data)
{
	if (Requested == SceneType::FollowWeather)
	{
		WeatherClient::Get().Tick();
		if (WeatherClient::Get().Latest().valid)
		{
			EnsureInner(WeatherClient::Get().Latest().suggestedScene, data, settings);
		}
	}
	else if (Requested == SceneType::AutoTime || Requested == SceneType::AutoSeason || Requested == SceneType::Holiday)
	{
		EnsureInner(ResolveAutoScene(Requested), data, settings);
	}
	if (Inner) Inner->Update(deltaSeconds, clockTime, settings, data);
}

void CompositeScene::Draw(ID2D1DeviceContext* dc, ID2D1DeviceContext3* dc3, DisplayData* data, const Setting& settings)
{
	if (Inner) Inner->Draw(dc, dc3, data, settings);

	if (Requested == SceneType::Holiday)
	{
		SYSTEMTIME st{};
		GetLocalTime(&st);
		if (st.wMonth == 12)
		{
			for (int i = 0; i < 18; ++i)
			{
				const float x = data->SceneRect.left + (data->Width * (i + 0.5f) / 18.0f);
				const float y = data->SceneRect.top + 16.0f + std::sin(i * 0.7f) * 6.0f;
				const COLORREF cols[] = { 0x000000FF, 0x0000FF00, 0x00FFD000, 0x00FF40A0 };
				auto brush = MakeBrush(dc, cols[i % 4], 0.85f);
				dc->FillEllipse(D2D1::Ellipse(D2D1::Point2F(x, y), 4.0f, 4.0f), brush.Get());
			}
		}
	}
}

void CompositeScene::OnSceneBoundsChanged(DisplayData* data, const Setting& settings)
{
	if (Inner) Inner->OnSceneBoundsChanged(data, settings);
	else Reset(data, settings);
}

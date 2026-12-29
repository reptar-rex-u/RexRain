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
	Spectrum.Reset();
	RainbowAlpha = 0;
	Sheen = 0;
	const int target = settings.MaxParticles * RainDrop::RAIN_DROP_MULTIPLIER;
	Drops.reserve(target);
	for (int i = 0; i < target; ++i) SpawnDrop(data, settings);
}

RainDrop RainScene::TakeDrop(DisplayData* data, const Setting& settings)
{
	RainDrop drop = Pool.empty() ? RainDrop(settings.WindSpeed, data) : std::move(Pool.back());
	if (!Pool.empty()) Pool.pop_back();
	const bool storm = Kind == SceneType::Storm || Kind == SceneType::Thunderstorm;
	const float speed = settings.FallSpeed / 50.0f * (Kind == SceneType::Thunderstorm ? 1.46f : storm ? 1.28f : Kind == SceneType::Rainbow ? .76f : 1.f);
	const float size = settings.ParticleSize / 50.0f;
	float opacity = settings.Opacity / 100.0f;
	if (settings.AudioReactive) opacity *= 0.55f + AudioMeter::Get().Level() * 0.7f;
	const int layer = RandomGenerator::GetInstance().GenerateInt(0, 2);
	const bool drizzle = Kind == SceneType::Drizzle;
	const bool hail = Kind == SceneType::Hail || (Kind == SceneType::Sleet && RandomGenerator::GetInstance().GenerateInt(0, 100) < 35);
	drop.Configure(speed, size * (storm ? 1.32f : Kind == SceneType::Rainbow ? .8f : 1.f), opacity, layer, drizzle, hail, settings.WindowSplash ? &Ledges : nullptr);
	drop.Reset(settings.WindSpeed, data);
	return drop;
}

void RainScene::SpawnDrop(DisplayData* data, const Setting& settings)
{
	Drops.push_back(TakeDrop(data, settings));
}

void RainScene::Update(const float deltaSeconds, const double clockTime, const Setting& settings, DisplayData* data)
{
	(void)clockTime;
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
	if (Kind == SceneType::Rainbow) intensity = (std::max)(5, intensity * 7 / 8);
	if (Kind == SceneType::Drizzle) intensity = (std::max)(5, intensity * 3 / 4);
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
			StrikeX = RandomGenerator::GetInstance().GenerateFloat(.15f,.85f);
		}
	}
}

void RainScene::Draw(ID2D1DeviceContext* dc, ID2D1DeviceContext3*, DisplayData* data, const Setting& settings)
{
	auto& paint = data->Paint;
	const float left = float(data->SceneRect.left), top = float(data->SceneRect.top);
	const float w = float(data->Width), h = float(data->Height), scale = data->ScaleFactor;
	const float opacity = settings.Opacity / 100.f;
	const float bottom = top+h;
	if (Kind == SceneType::Storm || Kind == SceneType::Thunderstorm)
	{
		for (int i=0; i<6; ++i)
			paint.Glow(left+w*(i*.21f+.045f*std::sin(MistPhase*2+i)),top,
				w*.33f,h*(.23f+.07f*std::cos(i+MistPhase)),RGB(50,74,114),opacity*.19f);
	}
	if (Lightning > .05f)
	{
		const float x = left + StrikeX*w, a = opacity*Lightning;
		paint.Glow(x,top,w,h,RGB(189,207,255),.32f*a);
		if (Kind == SceneType::Thunderstorm)
		{
			float px = x, py = top;
			for (int i=1; i<=24; ++i)
			{
				const float nx = x + scale*(i*6.f + 18.f*std::sin(StrikeX*80+i*i*1.7f) + 34.f*std::sin(i*.48f));
				const float ny = top + h*i*.022f;
				const float fade = a*(1.f-i/25.f);
				paint.Line(px,py,nx,ny,6*scale,RGB(162,182,255),fade*.23f);
				paint.Line(px,py,nx,ny,1.6f*scale,RGB(238,245,255),fade);
				if (i%6 == 2)
				{
					paint.Line(nx,ny,nx-42*scale,ny+31*scale,scale,RGB(210,226,255),fade*.7f);
					paint.Line(nx-42*scale,ny+31*scale,nx-35*scale,ny+65*scale,scale,RGB(210,226,255),fade*.43f);
				}
				px = nx;
				py = ny;
			}
		}
	}

	paint.Glow(left+w*.5f,bottom,w,36*scale,settings.ParticleColor,.17f*Sheen*opacity);
	if (Kind == SceneType::Drizzle || Kind == SceneType::Storm || Kind == SceneType::Thunderstorm)
	{
		for (int i=0; i<9; ++i)
			paint.Glow(left+w*(i/8.f+.09f*std::sin(MistPhase+i)),bottom-(30+25*(i%3))*scale,
				w*.26f, (i%2 ? 82 : 126)*scale,settings.ParticleColor,.11f*opacity);
	}

	if (Kind == SceneType::Rainbow)
	{
		// Sample the whole spectrum in one pass, including the paler reversed secondary bow.
		const D2D1_POINT_2F center{left+.5f*w,bottom+.14f*h};
		const float rx = (std::min)(.55f*w,1.15f*h), ry = (std::min)(rx,.86f*h);
		if (!Spectrum)
		{
			const D2D1_GRADIENT_STOP stops[] = {
				{0, ScenePaint::Color(RGB(222,239,255),0)},
				{.67f, ScenePaint::Color(RGB(203,228,255),.08f)},
				{.715f, ScenePaint::Color(RGB(181,134,255),.19f)},
				{.735f, ScenePaint::Color(RGB(163,104,255),.52f)},
				{.747f, ScenePaint::Color(RGB(99,126,255),.68f)},
				{.76f, ScenePaint::Color(RGB(76,210,255),.75f)},
				{.774f, ScenePaint::Color(RGB(115,251,163),.74f)},
				{.787f, ScenePaint::Color(RGB(255,244,125),.8f)},
				{.80f, ScenePaint::Color(RGB(255,170,83),.77f)},
				{.815f, ScenePaint::Color(RGB(255,97,106),.62f)},
				{.85f, ScenePaint::Color(RGB(255,145,128),0)},
				{.89f, ScenePaint::Color(RGB(255,149,126),0)},
				{.924f, ScenePaint::Color(RGB(255,163,105),.13f)},
				{.945f, ScenePaint::Color(RGB(189,249,150),.12f)},
				{.967f, ScenePaint::Color(RGB(120,161,255),.14f)},
				{1, ScenePaint::Color(RGB(193,130,255),0)}
			};
			Microsoft::WRL::ComPtr<ID2D1GradientStopCollection> ramp;
			if (SUCCEEDED(dc->CreateGradientStopCollection(stops,ARRAYSIZE(stops),&ramp)))
				dc->CreateRadialGradientBrush(D2D1::RadialGradientBrushProperties(center,{0,0},rx,ry),ramp.Get(),&Spectrum);
		}
		if (Spectrum)
		{
			Spectrum->SetOpacity(opacity*RainbowAlpha);
			dc->FillEllipse(D2D1::Ellipse(center,rx,ry),Spectrum.Get());
			for (int side : {-1,1})
				paint.Glow(center.x+side*rx*.75f,bottom,rx*.38f,ry*.26f,RGB(255,237,207),opacity*RainbowAlpha*.38f);
		}
	}

	for (const auto& drop : Drops) drop.Draw(dc);
}

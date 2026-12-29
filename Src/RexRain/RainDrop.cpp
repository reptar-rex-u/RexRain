#include "RainDrop.h"

#include <algorithm>
#include <d2d1.h>
#include <dcomp.h>
#include <wrl/client.h>

#include "MathUtil.h"
#include "RandomGenerator.h"

RainDrop::RainDrop(const int windDirectionFactor, DisplayData* pDispData):
	pDisplayData(pDispData), WindDirectionFactor(windDirectionFactor)
{
	Initialize();
}

RainDrop::RainDrop(RainDrop&& other) noexcept
{
	pDisplayData = other.pDisplayData;
	WindDirectionFactor = other.WindDirectionFactor;
	Pos = other.Pos;
	Vel = other.Vel;
	Radius = other.Radius;
	DropTrailLength = other.DropTrailLength;
	TrailDir = other.TrailDir;
	TouchedGround = other.TouchedGround;
	IsDead = other.IsDead;
	SplatterTime = other.SplatterTime;
	Splatters = std::move(other.Splatters);
	SpeedScale = other.SpeedScale;
	SizeScale = other.SizeScale;
	Opacity = other.Opacity;
	Layer = other.Layer;
	Drizzle = other.Drizzle;
	Hail = other.Hail;
	Ledges = other.Ledges;

	other.pDisplayData = nullptr;
	other.Splatters.clear();
	other.Ledges = nullptr;
}

RainDrop& RainDrop::operator=(RainDrop&& other) noexcept
{
	if (this != &other)
	{
		Splatters.clear();

		pDisplayData = other.pDisplayData;
		WindDirectionFactor = other.WindDirectionFactor;
		Pos = other.Pos;
		Vel = other.Vel;
		Radius = other.Radius;
		DropTrailLength = other.DropTrailLength;
		TrailDir = other.TrailDir;
		TouchedGround = other.TouchedGround;
		IsDead = other.IsDead;
		SplatterTime = other.SplatterTime;
		Splatters = std::move(other.Splatters);
		SpeedScale = other.SpeedScale;
		SizeScale = other.SizeScale;
		Opacity = other.Opacity;
		Layer = other.Layer;
		Drizzle = other.Drizzle;
		Hail = other.Hail;
		Ledges = other.Ledges;

		other.pDisplayData = nullptr;
		other.Splatters.clear();
		other.Ledges = nullptr;
	}
	return *this;
}

void RainDrop::Configure(const float speedScale, const float sizeScale, const float opacity, const int layer,
	const bool drizzle, const bool hail, const std::vector<SurfaceLedge>* ledges)
{
	SpeedScale = speedScale;
	SizeScale = sizeScale;
	Opacity = opacity;
	Layer = layer;
	Drizzle = drizzle;
	Hail = hail;
	Ledges = ledges;
}

void RainDrop::Reset(int windDirectionFactor, DisplayData* pDispData)
{
	pDisplayData = pDispData;
	WindDirectionFactor = windDirectionFactor;

	TouchedGround = false;
	IsDead = false;
	SplatterTime = 0.0f;
	Splatters.clear();
	Initialize();
}

void RainDrop::Initialize()
{
	const int xWidenToAccountForSlant = pDisplayData->Width / 3;
	Pos.x = static_cast<float>(RandomGenerator::GetInstance().GenerateInt(
		pDisplayData->SceneRect.left - xWidenToAccountForSlant,
		pDisplayData->SceneRect.right + xWidenToAccountForSlant));

	const int y = (RandomGenerator::GetInstance().GenerateInt(pDisplayData->SceneRect.top - pDisplayData->Height / 2,
	                                                          pDisplayData->SceneRect.top) / 10) * 10;
	Pos.y = static_cast<float>(y);

	const float layerSize = Layer == 0 ? 0.65f : (Layer == 2 ? 1.35f : 1.0f);
	Radius = (RandomGenerator::GetInstance().GenerateInt(4, 9) / 10.0f) * pDisplayData->ScaleFactor * SizeScale * layerSize;
	if (Hail) Radius *= 2.4f;
	if (Drizzle) Radius *= 0.81f;

	const float layerSpeed = Layer == 0 ? 0.7f : (Layer == 2 ? 1.25f : 1.0f);
	const float speedJitter = RandomGenerator::GetInstance().GenerateFloat(0.85f, 1.15f);
	Vel.x = WIND_MULTIPLIER * WindDirectionFactor * pDisplayData->ScaleFactor * SpeedScale;
	Vel.y = TERMINAL_VELOCITY_Y * pDisplayData->ScaleFactor * SpeedScale * layerSpeed * speedJitter;
	if (Drizzle) Vel.y *= 0.45f;
	if (Hail) Vel.y *= 1.15f;

	const float velMag = std::sqrt(Vel.x * Vel.x + Vel.y * Vel.y);
	TrailDir.x = Vel.x / velMag;
	TrailDir.y = Vel.y / velMag;

	DropTrailLength = RandomGenerator::GetInstance().GenerateInt(32, 82) * pDisplayData->ScaleFactor * SizeScale * layerSize;
	if (Drizzle) DropTrailLength *= 0.35f;
	if (Hail) DropTrailLength *= 0.25f;
}

RainDrop::~RainDrop()
{
}

bool RainDrop::DidTouchGround() const
{
	return TouchedGround;
}

bool RainDrop::IsReadyForErase() const
{
	return IsDead;
}

bool RainDrop::HitLedge(const float nextY)
{
	// Only the foreground layer is close enough to catch window tops. Mid and
	// distant rain keeps its long vertical fall through the whole display.
	if (!Ledges || Layer != 2) return false;
	for (const SurfaceLedge& ledge : *Ledges)
	{
		if (Pos.x >= ledge.left && Pos.x <= ledge.right && Pos.y < ledge.y && nextY >= ledge.y)
		{
			Pos.y = ledge.y;
			return true;
		}
	}
	return false;
}

void RainDrop::UpdatePosition(const float deltaSeconds)
{
	if (IsDead) return;

	if (!TouchedGround)
	{
		Pos.x += Vel.x * deltaSeconds;
		const float nextY = Pos.y + Vel.y * deltaSeconds;
		const bool ledge = HitLedge(nextY);
		if (!ledge) Pos.y = nextY;
		if (ledge || Pos.y + Radius >= pDisplayData->SceneRect.bottom)
		{
			TouchedGround = true;
			if (Pos.y + Radius >= pDisplayData->SceneRect.bottom)
			{
				Pos.y = static_cast<float>(pDisplayData->SceneRect.bottom);
			}

			if (MathUtil::IsPointInRect(pDisplayData->SceneRect, Pos) ||
				(Pos.x >= pDisplayData->SceneRect.left && Pos.x <= pDisplayData->SceneRect.right))
			{
				CreateSplatters();
			}
			else
			{
				IsDead = true;
			}
		}
	}
	else
	{
		for (auto & splatter : Splatters)
		{
			splatter.UpdatePosition(deltaSeconds);
		}
		SplatterTime += deltaSeconds;
		IsDead = SplatterTime >= SPLATTER_DURATION_SECONDS;
	}
}

void RainDrop::CreateSplatters()
{
	Splatters.reserve(MAX_SPLATTER_PER_RAINDROP_);
	const int count = Hail ? 2 : MAX_SPLATTER_PER_RAINDROP_;
	for (int i = 0; i < count; i++)
	{
		const int angleBounce = RandomGenerator::GetInstance().GenerateInt(20, 70, 110, 160);
		const float angleBounceRadians = angleBounce * (3.14f / 180.0f);

		const Vector2 velSplatter(SPLATTER_STARTING_VELOCITY * std::cos(angleBounceRadians) * pDisplayData->ScaleFactor,
	                          -SPLATTER_STARTING_VELOCITY * std::sin(angleBounceRadians) * pDisplayData->ScaleFactor * (Hail ? 1.4f : 1.0f));

		Splatters.emplace_back(pDisplayData, Pos, velSplatter);
	}
}

void RainDrop::Draw(ID2D1DeviceContext* dc) const
{
	const Vector2 prevPoint(Pos.x - DropTrailLength * TrailDir.x, Pos.y - DropTrailLength * TrailDir.y);
	const float a = (std::min)(1.f, Opacity * (.48f + Layer * .26f));
	auto& paint = pDisplayData->Paint;
	const float x = Pos.x, y = Pos.y;
	const float r = Radius * (Hail ? 1.65f : 1.7f);
	const auto tint = pDisplayData->DropColorBrush->GetColor();
	const COLORREF c = RGB(tint.r * 255, tint.g * 255, tint.b * 255);
	if (!TouchedGround && MathUtil::IsPointInRect(pDisplayData->SceneRect, Pos))
	{
		if (Hail)
		{
			paint.Line(prevPoint.x, prevPoint.y, x,y, r, c, a*.24f);
			paint.Glow(x,y,2*r,2*r,RGB(192,218,255),a*.42f);
			paint.Oval(x,y,r,r,c,a*.88f);
			paint.Oval(x-.28f*r,y-.32f*r,.45f*r,.4f*r,RGB(255,255,255),a);
		}
		else
		{
			if (auto* trail = pDisplayData->Trail.Get())
			{
				trail->SetStartPoint(prevPoint.ToD2DPoint());
				trail->SetEndPoint(Pos.ToD2DPoint());
				trail->SetOpacity(a);
				dc->DrawLine(prevPoint.ToD2DPoint(), Pos.ToD2DPoint(), trail, r);
			}
			else paint.Line(prevPoint.x,prevPoint.y,x,y,r,c,a);
			if (Layer == 2)
				paint.Glow(x,y,2.6f*r,4*r,c,a*.32f);
			paint.Oval(x,y,.68f*r,r,c,a);
		}
	}

	if (!Splatters.empty())
	{
		const float alpha = (1.f - SplatterTime / SPLATTER_DURATION_SECONDS) * a * (Drizzle ? .36f : .75f);
		pDisplayData->SplatterColorBrush->SetOpacity(alpha);
		if (!Hail && Layer > 0)
		{
			const float width = (2.f + 36.f * SplatterTime) * pDisplayData->ScaleFactor * SizeScale;
			dc->DrawEllipse(D2D1::Ellipse({x,y}, width, width*.16f), paint.Pen(c, alpha*.7f), .85f*pDisplayData->ScaleFactor);
		}

		for (const auto & splatter : Splatters)
		{
			splatter.Draw(dc, pDisplayData->SplatterColorBrush.Get());
		}
	}
}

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
	Radius = (RandomGenerator::GetInstance().GenerateInt(2, 7) / 10.0f) * pDisplayData->ScaleFactor * SizeScale * layerSize;
	if (Hail) Radius *= 2.4f;
	if (Drizzle) Radius *= 0.55f;

	const float layerSpeed = Layer == 0 ? 0.7f : (Layer == 2 ? 1.25f : 1.0f);
	const float speedJitter = RandomGenerator::GetInstance().GenerateFloat(0.85f, 1.15f);
	Vel.x = WIND_MULTIPLIER * WindDirectionFactor * pDisplayData->ScaleFactor * SpeedScale;
	Vel.y = TERMINAL_VELOCITY_Y * pDisplayData->ScaleFactor * SpeedScale * layerSpeed * speedJitter;
	if (Drizzle) Vel.y *= 0.45f;
	if (Hail) Vel.y *= 1.15f;

	const float velMag = std::sqrt(Vel.x * Vel.x + Vel.y * Vel.y);
	TrailDir.x = Vel.x / velMag;
	TrailDir.y = Vel.y / velMag;

	DropTrailLength = RandomGenerator::GetInstance().GenerateInt(30, 100) * pDisplayData->ScaleFactor * SizeScale * layerSize;
	if (Drizzle) DropTrailLength *= 0.4f;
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
	if (!Ledges) return false;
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

	const float nextY = Pos.y + Vel.y * deltaSeconds;
	Pos.x += Vel.x * deltaSeconds;
	Pos.y = nextY;

	if (!TouchedGround)
	{
		if (HitLedge(nextY) || Pos.y + Radius >= pDisplayData->SceneRect.bottom)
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
	const float layerOpacity = Layer == 0 ? 0.45f : (Layer == 2 ? 1.0f : 0.8f);
	ID2D1SolidColorBrush* brush = pDisplayData->DropColorBrush.Get();
	const float oldOpacity = brush->GetOpacity();
	brush->SetOpacity(Opacity * layerOpacity);

	if (Hail)
	{
		if (MathUtil::IsPointInRect(pDisplayData->SceneRect, Pos))
		{
			const D2D1_ELLIPSE e = D2D1::Ellipse(Pos.ToD2DPoint(), Radius, Radius);
			dc->FillEllipse(e, brush);
		}
	}
	else if (MathUtil::IsPointInRect(pDisplayData->SceneRect, Pos) && MathUtil::IsPointInRect(
		pDisplayData->SceneRect, prevPoint))
	{
		const Vector2 mid(Pos.x - DropTrailLength * 0.45f * TrailDir.x, Pos.y - DropTrailLength * 0.45f * TrailDir.y);
		brush->SetOpacity(Opacity * layerOpacity * 0.35f);
		dc->DrawLine(prevPoint.ToD2DPoint(), mid.ToD2DPoint(), brush, Radius * 0.7f);
		brush->SetOpacity(Opacity * layerOpacity);
		dc->DrawLine(mid.ToD2DPoint(), Pos.ToD2DPoint(), brush, Radius);
	}
	else if (MathUtil::IsPointInRect(pDisplayData->SceneRect, Pos) || MathUtil::IsPointInRect(
		pDisplayData->SceneRect, prevPoint))
	{
		D2D1_POINT_2F startPoint, endPoint;
		MathUtil::TrimLineSegment(pDisplayData->SceneRect, prevPoint.ToD2DPoint(), Pos.ToD2DPoint(), startPoint,
		                          endPoint);
		dc->DrawLine(startPoint, endPoint, brush, Radius);
	}

	brush->SetOpacity(oldOpacity);

	if (!Splatters.empty())
	{
		const float alpha =
			(std::max)(0.0f, 1.0f - SplatterTime / SPLATTER_DURATION_SECONDS) * 0.75f * Opacity;
		pDisplayData->SplatterColorBrush->SetOpacity(alpha);

		for (const auto & splatter : Splatters)
		{
			splatter.Draw(dc, pDisplayData->SplatterColorBrush.Get());
		}
	}
}

#pragma once
#include <vector>

#include "DisplayData.h"
#include "Splatter.h"
#include "Vector2.h"
#include "WindowSurfaces.h"

class RainDrop
{
public:
	RainDrop(int windDirectionFactor, DisplayData* pDispData);
	~RainDrop();

	RainDrop(RainDrop&& other) noexcept;
	RainDrop& operator=(RainDrop&& other) noexcept;
	RainDrop(const RainDrop&) = delete;
	RainDrop& operator=(const RainDrop&) = delete;

	bool DidTouchGround() const;
	bool IsReadyForErase() const;

	void UpdatePosition(float deltaSeconds);
	void Draw(ID2D1DeviceContext* dc) const;

	void Reset(int windDirectionFactor, DisplayData* pDispData);
	void Configure(float speedScale, float sizeScale, float opacity, int layer, bool drizzle, bool hail,
		const std::vector<SurfaceLedge>* ledges);

	static constexpr int RAIN_DROP_MULTIPLIER = 3;

private:
	static constexpr float SPLATTER_DURATION_SECONDS = 0.5f;
	static constexpr int MAX_SPLATTER_PER_RAINDROP_ = 3;
	static constexpr float TERMINAL_VELOCITY_Y = 1000;
	static constexpr float WIND_MULTIPLIER = 75;
	static constexpr float SPLATTER_STARTING_VELOCITY = 200.0f;

	DisplayData* pDisplayData;
	int WindDirectionFactor;

	Vector2 Pos;
	Vector2 Vel;
	float Radius;

	float DropTrailLength;
	Vector2 TrailDir;

	bool TouchedGround = false;
	bool IsDead = false;
	float SplatterTime = 0.0f;

	std::vector<Splatter> Splatters;

	float SpeedScale = 1.0f;
	float SizeScale = 1.0f;
	float Opacity = 1.0f;
	int Layer = 1;
	bool Drizzle = false;
	bool Hail = false;
	const std::vector<SurfaceLedge>* Ledges = nullptr;

	void Initialize();
	void CreateSplatters();
	bool HitLedge(float nextY);
};

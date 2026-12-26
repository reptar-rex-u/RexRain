#pragma once

#include "Scene.h"
#include "RainScene.h"
#include "SnowScene.h"
#include "Vector2.h"
#include <memory>
#include <vector>
#include <string>

class ParticleScene : public AmbientScene
{
public:
	explicit ParticleScene(SceneType kind) : Kind(kind) {}
	void Reset(DisplayData* data, const Setting& settings) override;
	void Update(float deltaSeconds, double clockTime, const Setting& settings, DisplayData* data) override;
	void Draw(ID2D1DeviceContext* dc, ID2D1DeviceContext3* dc3, DisplayData* data, const Setting& settings) override;

private:
	struct Particle
	{
		Vector2 Pos;
		Vector2 Vel;
		float Size = 2;
		float Rot = 0;
		float RotSpeed = 0;
		float Life = 1;
		float MaxLife = 1;
		float Phase = 0;
		int Glyph = 0;
		COLORREF Tint = 0x00FFFFFF;
	};

	struct Blob
	{
		Vector2 Pos;
		float Radius = 20;
		float Phase = 0;
		float Speed = 10;
	};

	SceneType Kind;
	std::vector<Particle> Particles;
	std::vector<Blob> Blobs;
	std::vector<float> Heap;
	float Time = 0;
	float ConfettiBurst = 0;
	std::unique_ptr<RainScene> RainLayer;
	std::unique_ptr<SnowScene> SnowLayer;

	int TargetCount(const Setting& settings, DisplayData* data) const;
	void Spawn(Particle& p, DisplayData* data, const Setting& settings, bool anywhere);
};

class CompositeScene final : public AmbientScene
{
public:
	explicit CompositeScene(SceneType requested) : Requested(requested) {}
	void Reset(DisplayData* data, const Setting& settings) override;
	void Update(float deltaSeconds, double clockTime, const Setting& settings, DisplayData* data) override;
	void Draw(ID2D1DeviceContext* dc, ID2D1DeviceContext3* dc3, DisplayData* data, const Setting& settings) override;
	void OnSceneBoundsChanged(DisplayData* data, const Setting& settings) override;

	void SetOverlayWindow(HWND hwnd, const RECT& monitorRect);

private:
	SceneType Requested;
	SceneType Active = SceneType::Rain;
	std::unique_ptr<AmbientScene> Inner;
	HWND OverlayHwnd = nullptr;
	RECT MonitorRect{};
	void EnsureInner(SceneType type, DisplayData* data, const Setting& settings);
};

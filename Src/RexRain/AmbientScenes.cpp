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

}

int ParticleScene::TargetCount(const Setting& settings, DisplayData* data) const
{
	int base = settings.MaxParticles;
	if (settings.AudioReactive) base = (std::max)(5, static_cast<int>(base * (0.55f + AudioMeter::Get().Level())));
	switch (Kind)
	{
	case SceneType::Fog:
	case SceneType::Aurora:
	case SceneType::FilmGrain:
	case SceneType::LavaLamp:
	case SceneType::Ink: return 0;
	case SceneType::Butterflies: return (std::max)(4, base / 4);
	case SceneType::Fireflies: return base * 2;
	case SceneType::Stars: return base * 4;
	case SceneType::Constellations: return base * 3;
	case SceneType::Bokeh: return base;
	case SceneType::Pollen: return base * 3;
	case SceneType::Matrix: return base;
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
	if (Kind != SceneType::Constellations) p.Tint = settings.ParticleColor;
	p.Pos.x = rng.GenerateFloat(static_cast<float>(data->SceneRect.left), static_cast<float>(data->SceneRect.right));
	p.Pos.y = anywhere
		? rng.GenerateFloat(static_cast<float>(data->SceneRect.top), static_cast<float>(data->SceneRect.bottom))
		: static_cast<float>(data->SceneRect.top) - rng.GenerateFloat(8, 38);

	const float wind = settings.WindSpeed * 20.0f * data->ScaleFactor;
	const float spd = SpeedOf(settings);

	switch (Kind)
	{
	case SceneType::Leaves:
		p.Size = rng.GenerateFloat(8, 15) * data->ScaleFactor * SizeOf(settings);
		p.Vel = Vector2(wind * 0.4f + rng.GenerateFloat(-20, 20), rng.GenerateFloat(40, 90) * spd);
		p.Tint = p.Glyph%4==0 ? RGB(210,62,35) : p.Glyph%4==1 ? RGB(241,187,59) :
			p.Glyph%4==2 ? RGB(195,101,36) : RGB(255,139,34);
		break;
	case SceneType::Blossoms:
		p.Size = rng.GenerateFloat(4, 8) * data->ScaleFactor * SizeOf(settings);
		p.Vel = Vector2(wind * 0.3f + rng.GenerateFloat(-15, 15), rng.GenerateFloat(25, 55) * spd);
		p.Tint = p.Glyph%2 ? RGB(255,184,209) : RGB(255,221,232);
		break;
	case SceneType::FirefliesRain:
	case SceneType::Fireflies:
		p.Size = rng.GenerateFloat(2, 4) * data->ScaleFactor * SizeOf(settings);
		p.Vel = Vector2(rng.GenerateFloat(-18, 18), rng.GenerateFloat(-12, 12));
		p.Tint = p.Glyph%3 ? RGB(210,255,79) : RGB(255,191,60);
		p.Life = p.MaxLife = rng.GenerateFloat(2, 5);
		break;
	case SceneType::Pollen:
		p.Size = rng.GenerateFloat(1.2f, 2.8f) * data->ScaleFactor * SizeOf(settings);
		p.Vel = Vector2(rng.GenerateFloat(-8, 8) + wind * 0.1f, rng.GenerateFloat(-6, 10) * spd);
		break;
	case SceneType::Butterflies:
		p.Size = rng.GenerateFloat(7.7f, 12.6f) * data->ScaleFactor * SizeOf(settings);
		p.Vel = Vector2(rng.GenerateFloat(-30, 30), rng.GenerateFloat(-20, 20));
		p.Tint = p.Glyph%3==0 ? RGB(90,195,255) : p.Glyph%3==1 ? RGB(255,168,53) : RGB(241,130,226);
		break;
	case SceneType::Stars:
		p.Size = rng.GenerateFloat(0.65f, 2.6f) * data->ScaleFactor * SizeOf(settings);
		p.Vel = Vector2(rng.GenerateFloat(-4, 4), rng.GenerateFloat(-2, 2));
		if (p.Glyph%6 == 1) p.Tint = RGB(255,221,171);
		if (p.Glyph%6 == 2) p.Tint = RGB(168,183,255);
		p.Life = p.MaxLife = 999;
		break;
	case SceneType::Bokeh:
		if (p.Glyph%3 == 1) p.Tint = RGB(255,171,117);
		if (p.Glyph%3 == 2) p.Tint = RGB(171,144,255);
		p.Size = rng.GenerateFloat(18, 48) * data->ScaleFactor * SizeOf(settings);
		p.Vel = Vector2(rng.GenerateFloat(-12, 12), rng.GenerateFloat(-8, 8));
		break;
	case SceneType::Matrix:
		p.Size = (12.f+p.Glyph%5) * data->ScaleFactor * SizeOf(settings);
		p.Vel = Vector2(0, rng.GenerateFloat(80, 180) * spd);
		p.Tint = p.Glyph%4 ? RGB(92,255,140) : RGB(61,240,195);
		break;
	case SceneType::Confetti:
		p.Size = rng.GenerateFloat(4, 8) * data->ScaleFactor * SizeOf(settings);
		p.Vel = Vector2(rng.GenerateFloat(-40, 40), rng.GenerateFloat(60, 140) * spd);
		p.Tint = RGB(rng.GenerateInt(80, 255), rng.GenerateInt(80, 255), rng.GenerateInt(80, 255));
		break;
	case SceneType::Wind:
		p.Size = rng.GenerateFloat(2, 5) * data->ScaleFactor * SizeOf(settings);
		if (!anywhere) p.Pos.x = float(wind >= 0 ? data->SceneRect.left : data->SceneRect.right);
		p.Pos.y = rng.GenerateFloat(static_cast<float>(data->SceneRect.top), static_cast<float>(data->SceneRect.bottom));
		p.Vel = Vector2((wind == 0 ? 80.0f : wind * 12.0f) * spd, rng.GenerateFloat(-10, 10));
		break;
	case SceneType::Constellations:
		p.Depth = rng.GenerateFloat(0.f, 1.f);
		p.Size = (.82f + 2.85f*p.Depth*p.Depth) * data->ScaleFactor * SizeOf(settings);
		p.Vel = Vector2(rng.GenerateFloat(-6, 6), rng.GenerateFloat(-6, 6));
		p.Vel.x *= (.35f + .85f*p.Depth) * data->ScaleFactor;
		p.Vel.y *= (.35f + .85f*p.Depth) * data->ScaleFactor;
		p.Life = p.MaxLife = 999;
		break;
	default:
		p.Vel = Vector2(wind * 0.2f, rng.GenerateFloat(20, 50) * spd);
		break;
	}
}

void ParticleScene::Reset(DisplayData* data, const Setting& settings)
{
	LastCount = -1;
	Particles.clear();
	Blobs.clear();
	if (Kind == SceneType::Leaves || Kind == SceneType::Blossoms)
		Heap.assign((std::max)(1, data->Width / 8), 0.0f);
	Time = 0;
	Grain.Reset();

	if (Kind == SceneType::FirefliesRain)
	{
		RainLayer = std::make_unique<RainScene>(SceneType::Rain);
		RainLayer->Reset(data, settings);
	}

	const int n = TargetCount(settings, data);
	Particles.resize(n);
	for (auto& p : Particles) Spawn(p, data, settings, true);

	if (Kind == SceneType::Fog || Kind == SceneType::LavaLamp || Kind == SceneType::Ink)
	{
		const int blobs = Kind == SceneType::LavaLamp ? 10 : (Kind == SceneType::Ink ? 8 : 6);
		Blobs.resize(blobs);
		for (int i = 0; i < blobs; ++i)
		{
			Blobs[i].Pos.x = RandomGenerator::GetInstance().GenerateFloat(static_cast<float>(data->SceneRect.left), static_cast<float>(data->SceneRect.right));
			Blobs[i].Pos.y = RandomGenerator::GetInstance().GenerateFloat(static_cast<float>(data->SceneRect.top), static_cast<float>(data->SceneRect.bottom));
			if (Kind == SceneType::LavaLamp)
				Blobs[i].Pos.x = data->SceneRect.left + data->Width*(i+.5f)/blobs;
			Blobs[i].Radius = RandomGenerator::GetInstance().GenerateFloat(34, 148) * data->ScaleFactor;
			Blobs[i].Phase = RandomGenerator::GetInstance().GenerateFloat(0, 6.28f);
			Blobs[i].Speed = RandomGenerator::GetInstance().GenerateFloat(6, 30);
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

	for (auto& p : Particles)
	{
		p.Phase += dt;
		p.Rot += p.RotSpeed * dt;
		const bool floating = Kind == SceneType::FirefliesRain || Kind == SceneType::Fireflies ||
			Kind == SceneType::Bokeh || Kind == SceneType::Pollen || Kind == SceneType::Butterflies;
		if (floating) p.Life -= dt;

		if (Kind == SceneType::FirefliesRain || Kind == SceneType::Fireflies || Kind == SceneType::Butterflies)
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

		if (Kind == SceneType::Wind)
			p.Vel.y = 19.f * data->ScaleFactor * std::sin(p.Pos.x / (120.f*data->ScaleFactor) + Time);
		p.Pos.x += p.Vel.x * dt;
		p.Pos.y += p.Vel.y * dt;

		const bool off =
			p.Pos.y > data->SceneRect.bottom + (Kind == SceneType::Matrix ? 18*p.Size : p.Size) ||
			p.Pos.y < data->SceneRect.top - (std::max)(40.f, p.Size) ||
			p.Pos.x < data->SceneRect.left - (Kind == SceneType::Wind ? 28*p.Size : (std::max)(50.f,p.Size)) ||
			p.Pos.x > data->SceneRect.right + (Kind == SceneType::Wind ? 28*p.Size : (std::max)(50.f,p.Size)) ||
			p.Life <= 0;

		if (off)
		{
			if (Kind == SceneType::Leaves || Kind == SceneType::Blossoms)
			{
				if (!Heap.empty() && p.Pos.y > data->SceneRect.bottom - 4)
				{
					int col = static_cast<int>((p.Pos.x - data->SceneRect.left) / 8);
					if (col < 0) col = 0;
					if (col >= static_cast<int>(Heap.size())) col = static_cast<int>(Heap.size()) - 1;
					Heap[col] = (std::min)(Heap[col] + p.Size * 0.35f, data->Height * 0.12f);
				}
			}
			Spawn(p, data, settings, floating || Kind == SceneType::Stars || Kind == SceneType::Constellations);
		}
	}

	for (auto& b : Blobs)
	{
		b.Phase += dt * (.19f+.013f*b.Speed) * SpeedOf(settings);
		if (Kind == SceneType::LavaLamp)
		{
			b.Pos.y -= b.Speed * dt * SpeedOf(settings) * data->ScaleFactor;
			b.Pos.x += std::sin(b.Phase) * 12.0f * dt;
			if (b.Pos.y < data->SceneRect.top - b.Radius) b.Pos.y = static_cast<float>(data->SceneRect.bottom) + b.Radius;
		}
		else if (Kind == SceneType::Ink)
		{
			b.Radius += (.4f*b.Speed+3.f) * dt * data->ScaleFactor * SpeedOf(settings);
			if (b.Radius > 175.0f * data->ScaleFactor)
			{
				b.Radius = 1.0f * data->ScaleFactor;
				b.Pos.x = RandomGenerator::GetInstance().GenerateFloat(static_cast<float>(data->SceneRect.left), static_cast<float>(data->SceneRect.right));
				b.Pos.y = RandomGenerator::GetInstance().GenerateFloat(static_cast<float>(data->SceneRect.top), static_cast<float>(data->SceneRect.bottom));
			}
		}
		else
		{
			b.Pos.x += std::sin(b.Phase) * b.Speed * dt * data->ScaleFactor * 2.0f;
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
	auto& art = data->Paint;
	const float left = float(data->SceneRect.left), top = float(data->SceneRect.top);
	const float w = float(data->Width), h = float(data->Height), scale = data->ScaleFactor;
	const COLORREF tint = settings.ParticleColor, white = RGB(255,255,255);
	D2D1_MATRIX_3X2_F original;
	dc->GetTransform(&original);

	if (Kind == SceneType::Aurora)
	{
		// Overlap soft vertical shafts along two travelling wave fronts.
		for (int layer=0; layer<2; ++layer)
		{
			const float t = Time * (.28f + .09f*layer) + layer*4;
			for (int i=-4; i<=164; ++i)
			{
				const float u = i/160.f;
				const float fold = std::sin(12*u+t+1.6f*std::sin(5*u-t));
				const float x = left+w*u;
				const float y = top+h*(.215f+.125f*layer+.07f*fold+.052f*std::sin(7*u-t));
				const float length = h*(.19f+.065f*std::sin(19*u+t)+.03f*std::sin(i*2.7f+t));
				const float a = opacity*(.65f+.35f*std::sin(16*u-t));
				art.Glow(x,y-length*.4f,w*.0038f,length*.65f,RGB(170,255,232),a*.13f*(.6f+.4f*std::cos(i*.81f+t)));
				art.Glow(x,y-length*.62f,w*.022f,length,layer ? RGB(90,160,255) : RGB(172,98,255),a*.11f);
				art.Glow(x,y-length*.29f,w*.012f,length*.56f,layer ? RGB(52,217,255) : RGB(61,255,178),a*.24f);
				art.Glow(x,y,w*.017f,h*.026f,layer ? RGB(123,209,255) : RGB(130,255,207),a*.19f);
			}
		}
		return;
	}

	if (Kind == SceneType::Fog || Kind == SceneType::Ink || Kind == SceneType::LavaLamp)
	{
		for (size_t blobIndex = 0; blobIndex < Blobs.size(); ++blobIndex)
		{
			const auto& b = Blobs[blobIndex];
			const float x = b.Pos.x, y = b.Pos.y, r = b.Radius, t = b.Phase;
			if (Kind == SceneType::Fog)
			{
				for (int j=-3; j<=3; ++j)
				{
					const float u = t+j*1.8f;
					art.Glow(x+j*w*.072f,y+.85f*r*std::cos(u),w*.17f,r*.62f,tint,.068f*opacity);
					art.Glow(x+j*w*.076f,y+.48f*r*std::sin(u),w*.29f,
						(.96f+.4f*std::cos(u))*r,tint,.098f*opacity);
				}
			}
			else if (Kind == SceneType::Ink)
			{
				// Dense pigment at the source disperses into translucent curling filaments.
				const float age = r/(175*scale);
				const float a = opacity*std::sin(age*3.14159f);
				const COLORREF pigments[] = {RGB(68,98,185),RGB(139,75,178),RGB(34,148,168),tint};
				const COLORREF ink = pigments[blobIndex%4];
				const float seed = float(blobIndex)*2.7f;
				art.Glow(x,y,r,r*.82f,ink,a*.48f);
				for (int arm=0; arm<6; ++arm)
				{
					const float twist = seed+arm*2.4f;
					float px=x, py=y;
					for (int j=1; j<=24; ++j)
					{
						const float u = j/24.f;
						const float theta = twist+t*.19f+u*3.3f*std::sin(twist*7+t*.48f);
						const float len = r*u*(.82f+.29f*std::cos(twist*5+t));
						const float radius = r*(.25f-.19f*u)*(.92f+.36f*std::sin(u*12+arm+t));
						const float nx = x+len*std::cos(theta)+u*r*.22f*std::sin(t);
						const float ny = y+len*std::sin(theta)+r*u*u*.63f;
						art.Glow(nx,ny,radius*1.6f,radius,ink,a*.19f);
						art.Line(px,py,nx,ny,radius*.2f,RGB(9,12,35),a*.45f);
						art.Line(px+radius*.21f,py,nx+radius*.21f,ny,scale*.85f,ink,a*.48f);
						px=nx;
						py=ny;
					}
				}
				art.Glow(x,y,r*.56f,r*.48f,RGB(6,9,29),a*.92f);
			}
			else
			{
				const COLORREF wax[] = { RGB(255,55,44), RGB(255,118,36), RGB(244,39,106), RGB(212,65,152) };
				const COLORREF hot = wax[blobIndex%4];
				const float rx = r*(.59f+.12f*std::sin(t)), ry = r*(.8f+.16f*std::cos(t));
				art.Glow(x,y,r*1.6f,r*1.85f,hot,opacity*.48f);
				// A continuous contour stretches into a neck as the wax rises.
				Microsoft::WRL::ComPtr<ID2D1PathGeometry> shape;
				Microsoft::WRL::ComPtr<ID2D1GeometrySink> sink;
				if (FAILED(data->Factory->CreatePathGeometry(&shape)) || FAILED(shape->Open(&sink))) continue;
				for (int j=0; j<64; ++j)
				{
					const float u=j*.09817477f;
					const float v=std::sin(u);
					const float width = 1+.16f*std::sin(3*u+t)+.08f*std::sin(5*u-2*t)
						-.32f*std::exp(-12*(v+.2f)*(v+.2f))*(1+std::sin(t))*.5f;
					const D2D1_POINT_2F pt{x+rx*(std::cos(u)*width+.22f*v*std::sin(t)), y+ry*v};
					if (j==0) sink->BeginFigure(pt,D2D1_FIGURE_BEGIN_FILLED);
					else sink->AddLine(pt);
				}
				sink->EndFigure(D2D1_FIGURE_END_CLOSED);
				if (SUCCEEDED(sink->Close()))
				{
					dc->FillGeometry(shape.Get(),art.Pen(hot,opacity*.54f));
					dc->DrawGeometry(shape.Get(),art.Pen(RGB(255,179,111),opacity*.38f),scale);
				}
				art.Glow(x+std::sin(t)*r*.15f,y+.27f*r,rx,ry*.74f,blobIndex%2 ? RGB(255,203,55) : RGB(255,152,31),opacity*.84f);
				art.Glow(x-rx*.32f,y-ry*.5f,rx*.48f,ry*.29f,RGB(255,222,141),opacity*.62f);
				for (size_t k=0;k<blobIndex%4;++k)
				{
					const float f=t+float(k)*2.1f;
					const float sr=r*(.1f+.07f*std::cos(f));
					const float sx=x+rx*.56f*std::sin(f), sy=y-ry*(1.25f+.4f*std::sin(f));
					art.Oval(sx,sy,sr,sr*1.2f,hot,opacity*.64f);
					art.Glow(sx,sy,sr,sr,RGB(255,200,97),opacity*.7f);
				}
			}
		}
		return;
	}

	if (Kind == SceneType::FilmGrain)
	{
		if (!Grain)
		{
			// Tile a premultiplied light/dark noise texture, shifting at film cadence.
			std::vector<UINT32> pixels(256*256);
			unsigned seed = 173;
			for (auto& pixel : pixels)
			{
				seed = seed*1664525u+1013904223u;
				const unsigned alpha = (seed>>24)/7;
				pixel = alpha * ((seed & 0x8000) ? 0x01010101u : 0x01000000u);
			}
			Microsoft::WRL::ComPtr<ID2D1Bitmap> tile;
			auto props = D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED));
			if (FAILED(dc->CreateBitmap({256,256},pixels.data(),1024,props,&tile))) return;
			auto wrap = D2D1::BitmapBrushProperties(D2D1_EXTEND_MODE_WRAP,D2D1_EXTEND_MODE_WRAP,
				D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR);
			if (FAILED(dc->CreateBitmapBrush(tile.Get(),wrap,&Grain))) return;
		}
		const int frame = int(Time*24*SpeedOf(settings));
		Grain->SetTransform(D2D1::Matrix3x2F::Translation(float((frame*73+frame%11*43)%256),float((frame*131+frame%7*59)%256)));
		Grain->SetOpacity(opacity*.8f);
		dc->FillRectangle({left,top,left+w,top+h},Grain.Get());
		return;
	}

	if (Kind == SceneType::Matrix)
	{
		if (!Format)
		{
			Microsoft::WRL::ComPtr<IDWriteFactory> factory;
			if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),reinterpret_cast<IUnknown**>(factory.GetAddressOf())))) return;
			if (FAILED(factory->CreateTextFormat(L"Consolas",nullptr,DWRITE_FONT_WEIGHT_NORMAL,DWRITE_FONT_STYLE_NORMAL,
				DWRITE_FONT_STRETCH_NORMAL,14.f,L"en-us",&Format))) return;
		}
		for (const auto& p : Particles)
		{
			const float k = p.Size/12;
			dc->SetTransform(D2D1::Matrix3x2F::Scale(k,k)*D2D1::Matrix3x2F::Translation(p.Pos.x,p.Pos.y)*original);
			art.Glow(4,8,16,22,p.Tint,opacity*.44f);
			const int count = 6+p.Glyph%8;
			for (int j=0; j<count; ++j)
			{
				const float y = -16.f*j, a = 1.f-j/float(count);
				const wchar_t ch = L"0123456789ABCDEF"[(p.Glyph*13+j*j*3+j*7+int(p.Phase*(j%3+1)))%16];
				dc->DrawText(&ch,1,Format.Get(),D2D1::RectF(0,y,16,y+20),
					art.Pen(j ? p.Tint : RGB(209,255,227),opacity*a*a),D2D1_DRAW_TEXT_OPTIONS_NO_SNAP);
			}
		}
		dc->SetTransform(original);
		return;
	}

	if (Kind == SceneType::Constellations)
	{
		// Each slot has a random position. Preserve its color when it respawns.
		const int count = static_cast<int>(Particles.size());
		if (LastCount != count || LastMix != settings.StarColors || LastTint != tint)
		{
			LastCount = count;
			LastMix = settings.StarColors;
			LastTint = tint;
			const StarMix counts = AllocateStars(LastMix, count);
			size_t slot = 0;
			for (int i = 0; i < 5; ++i)
				for (int j = 0; j < counts[i]; ++j)
					Particles[slot++].Tint = i == 0 ? tint : StarAccents[i-1];
		}
		for (auto& star : Particles) star.LinkStrength = 0;

		// Leave the distant stars scattered. Short links fade out as groups drift apart.
		const float spacing = std::sqrt(w*h / float((std::max)(size_t(1), Particles.size())));
		const float reach = (std::min)(.86f*spacing, 115.f*scale);
		for (size_t i=0; i<Particles.size(); ++i)
			for (size_t j=i+1; j<Particles.size(); ++j)
			{
				if (Particles[i].Depth < .2f || Particles[j].Depth < .2f) continue;
				const auto& a = Particles[i].Pos;
				const auto& b = Particles[j].Pos;
				const float d2 = Vector2(a.x-b.x,a.y-b.y).magSq();
				if (d2 >= reach*reach) continue;
				const float fade = 1-d2/(reach*reach);
				Particles[i].LinkStrength = (std::max)(Particles[i].LinkStrength, fade);
				Particles[j].LinkStrength = (std::max)(Particles[j].LinkStrength, fade);
				art.StarLink(a.ToD2DPoint(), b.ToD2DPoint(), scale*.9f,
					Particles[i].Tint, Particles[j].Tint, opacity*.43f*fade);
			}
	}

	if (RainLayer) RainLayer->Draw(dc,dc3,data,settings);

	for (const auto& p : Particles)
	{
		const float x = p.Pos.x, y = p.Pos.y, r = p.Size, t = p.Phase;
		const float pulse = .5f+.5f*std::sin(t*(1.6f+.07f*p.Glyph));
		const float fade = (std::clamp)((std::min)(p.Life,p.MaxLife-p.Life)*1.4f,0.f,1.f);
		const COLORREF c = p.Tint;
		switch (Kind)
		{
		case SceneType::Constellations:
		{
			const float a = opacity*(.54f + .46f*p.Depth)*(.88f + .12f*pulse);
			// Fade the glint smoothly as the first line comes into view.
			const float solo = (std::max)(0.f, 1.f - 8.f*p.LinkStrength);
			const float beat = .5f + .5f*std::sin(t*(.81f + .043f*p.Glyph) + p.RotSpeed);
			const float peak = beat*beat*beat*beat;
			const float glint = solo*peak*peak*opacity*(.45f+.55f*p.Depth);
			art.Glow(x,y,r*4,r*4,c,a*.38f);
			if (glint > .01f)
			{
				art.Glow(x,y,r*5,r*5,c,glint*.55f);
				art.Glow(x,y,r*4,r*.55f,c,glint);
				art.Glow(x,y,r*.55f,r*5,c,glint);
			}
			const float flare = a*(std::clamp)((p.Depth-.76f)/.24f, 0.f, 1.f);
			if (flare > .01f)
			{
				art.Glow(x,y,r*6,r*6,c,flare*.42f);
				art.Glow(x,y,r*6,r*.43f,c,flare);
				art.Glow(x,y,r*.43f,r*6,c,flare);
				dc->SetTransform(D2D1::Matrix3x2F::Rotation(58.f, {x,y})*original);
				art.Glow(x,y,r*5,r*.29f,c,flare*.7f);
				art.Glow(x,y,r*.29f,r*4,c,flare*.48f);
				dc->SetTransform(original);
			}
			art.Oval(x,y,r,r,c,a + flare*.3f);
			art.Oval(x,y,r*.48f,r*.48f,white,a*p.Depth*.8f + glint*.48f);
			break;
		}
		case SceneType::Stars:
		{
			const float a = opacity*(.58f+.42f*pulse);
			art.Glow(x,y,r*6,r*6,c,a*.56f);
			if (p.Glyph%6 == 0)
			{
				art.Glow(x,y,r*7,r*.7f,c,a);
				art.Glow(x,y,r*.7f,r*8,c,a);
			}
			art.Oval(x,y,r,r,c,a);
			art.Oval(x,y,r*.54f,r*.54f,white,a);
			break;
		}
		case SceneType::Fireflies:
		case SceneType::FirefliesRain:
		case SceneType::Pollen:
		{
			const bool pollen = Kind == SceneType::Pollen;
			const float a = fade*opacity*(pollen ? .6f+.4f*pulse : .18f+.82f*pulse*pulse);
			const float spread = r*(pollen ? 4 : 7+3*pulse);
			if (!pollen) art.Glow(x-p.Vel.x*.18f,y-p.Vel.y*.18f,r*2,r*2,c,a*.3f);
			art.Glow(x,y,spread,spread,c,a*.39f);
			art.Glow(x,y,r*2,r*2,c,a);
			art.Oval(x,y,r*.58f,r*.58f,pollen ? c : RGB(255,255,191),a);
			break;
		}
		case SceneType::Bokeh:
		{
			const float a = fade*opacity*(.55f+.45f*pulse);
			art.Glow(x,y,r*1.6f,r*1.6f,c,.23f*a);
			art.Oval(x,y,r,r,c,.12f*a);
			dc->DrawEllipse(D2D1::Ellipse({x,y},r,r),art.Pen(c,.12f*a),r*.09f);
			art.Glow(x-.28f*r,y-.44f*r,r*.57f,r*.31f,white,.21f*a);
			break;
		}
		case SceneType::Wind:
		{
			float px=x, py=y;
			for (int j=1; j<=12; ++j)
			{
				const float u=j/12.f;
				const float nx=x-std::copysign((19+p.Glyph%10)*r*u,p.Vel.x);
				const float ny=y+r*(.8f+.1f*(p.Glyph%12))*(std::sin(t+u*4)-std::sin(t));
				art.Line(px,py,nx,ny,r*(.45f-.27f*u),c,opacity*.55f*std::sin((u-.04f)*3.14f));
				px=nx;
				py=ny;
			}
			break;
		}
		default:
		{
			const float angle = Kind == SceneType::Butterflies ? 24*std::sin(t*1.7f) : p.Rot*57.296f;
			dc->SetTransform(D2D1::Matrix3x2F::Rotation(angle)*D2D1::Matrix3x2F::Translation(x,y)*original);
			const float b = r*(.11f+.39f*std::abs(std::sin(t*2)));
			if (Kind == SceneType::Leaves)
			{
				// Taper both ends and shade the underside of the central vein.
				for (int j=-7; j<=7; ++j)
				{
					const float u = j/8.f, height = b*(1-u*u);
					art.Oval(r*u,0,r*.14f,height,c,opacity*.83f);
				}
				art.Glow(-r*.24f,-b*.35f,r*.9f,b*.65f,RGB(255,225,118),opacity*.65f);
				art.Line(-1.38f*r,0,r,0,.09f*r,RGB(105,52,24),opacity);
				for (int j=-2; j<=1; ++j)
					for (int side : {-1,1})
						art.Line(j*.3f*r,0,(j*.3f+.29f)*r,side*b*.72f,.06f*r,RGB(255,216,122),opacity*.78f);
			}
			else if (Kind == SceneType::Blossoms)
			{
				if (p.Glyph%7==0)
				{
					for (int j=0;j<5;++j)
						art.Oval(.65f*r*std::cos(j*1.257f),.65f*r*std::sin(j*1.257f),r*.5f,r*.5f,c,opacity);
					art.Oval(0,0,r*.29f,r*.29f,RGB(255,191,93),opacity);
					dc->SetTransform(original);
					break;
				}
				art.Oval(-.23f*r,0,.76f*r,b,c,opacity);
				for (int side : {-1,1})
					art.Oval(.39f*r,side*.53f*b,r*.6f,b*.72f,c,opacity);
				art.Glow(-.56f*r,0,r*.77f,b,RGB(252,85,146),opacity*.88f);
				art.Line(-.65f*r,0,.61f*r,0,r*.09f,white,opacity*.72f);
			}
			else if (Kind == SceneType::Confetti)
			{
				dc->FillRectangle({-r,-b,r,b},art.Pen(c,opacity));
				const float shine = r*.72f*std::sin(t*3);
				dc->FillRectangle({shine-.2f*r,-b,shine+.2f*r,b},art.Pen(white,opacity*.62f));
			}
			else if (Kind == SceneType::Butterflies)
			{
				const float wing = r*(.13f+.87f*std::abs(std::sin(t*(6.8f+.12f*p.Glyph))));
				const float a = opacity*fade;
				const COLORREF edge = RGB(50,32,67);
				for (int side : {-1,1})
				{
					const float u = wing*side;
					art.Oval(.59f*u,.35f*r,.54f*wing,.49f*r,edge,a);
					art.Oval(.59f*u,.35f*r,.43f*wing,.38f*r,c,a);
					art.Oval(.74f*u,-.34f*r,.75f*wing,.6f*r,edge,a);
					art.Oval(.68f*u,-.32f*r,.59f*wing,.48f*r,c,a);
					art.Line(0,0,1.14f*u,-.58f*r,r*.07f,edge,a*.74f);
					art.Oval(.79f*u,.45f*r,.12f*wing,.13f*r,white,a*.72f);
					art.Oval(1.12f*u,-.56f*r,.12f*wing,.12f*r,white,a);
					art.Line(0,-.39f*r,side*.29f*r,-.87f*r,.06f*r,edge,a);
				}
				art.Oval(0,0,.12f*r,.67f*r,edge,a);
			}
			dc->SetTransform(original);
		}
		}
	}

	for (size_t i=0; i<Heap.size(); ++i)
	{
		if (Heap[i] <= .5f) continue;
		const COLORREF c = Kind == SceneType::Blossoms ? RGB(255,172,204) : RGB(227,121,42);
		art.Oval(left+float(i*8)+4,top+h,7,Heap[i],c,opacity*.75f);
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
				const float r = 4.f*data->ScaleFactor;
				const float a = OpacityOf(settings)*(.82f+.18f*std::sin(i*1.72f+float(GetTickCount64()%60000)*.0020944f));
				data->Paint.Glow(x,y,r*7,r*7,cols[i%4],a*.68f);
				data->Paint.Oval(x,y,r,r*1.35f,cols[i%4],a);
				data->Paint.Oval(x-r*.2f,y-r*.3f,r*.42f,r*.58f,RGB(255,250,213),a);
			}
		}
	}
}

void CompositeScene::OnSceneBoundsChanged(DisplayData* data, const Setting& settings)
{
	if (Inner) Inner->OnSceneBoundsChanged(data, settings);
	else Reset(data, settings);
}

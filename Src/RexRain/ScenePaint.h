#pragma once

#include <d2d1_3.h>
#include <wrl/client.h>
#include <algorithm>
#include <map>

// Brushes belong to one display device. Reposition gradients instead of
// rebuilding stop collections for each particle or animation frame.
class ScenePaint
{
	using Radial = Microsoft::WRL::ComPtr<ID2D1RadialGradientBrush>;
	Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> solid;
	std::map<COLORREF, Radial> halos;
	std::map<std::pair<COLORREF, COLORREF>, Microsoft::WRL::ComPtr<ID2D1LinearGradientBrush>> links;
	ID2D1DeviceContext* dc = nullptr;

public:
	void Init(ID2D1DeviceContext* context)
	{
		dc = context;
		dc->CreateSolidColorBrush(D2D1::ColorF(1.f, 1.f, 1.f), &solid);
	}

	static D2D1_COLOR_F Color(COLORREF c, float a)
	{
		return D2D1::ColorF(GetRValue(c)/255.f, GetGValue(c)/255.f, GetBValue(c)/255.f,
			(std::clamp)(a, 0.f, 1.f));
	}

	ID2D1SolidColorBrush* Pen(COLORREF c, float a)
	{
		solid->SetColor(Color(c, a));
		return solid.Get();
	}

	void Oval(float x, float y, float rx, float ry, COLORREF c, float a)
	{
		dc->FillEllipse(D2D1::Ellipse({x,y}, rx, ry), Pen(c,a));
	}

	void Line(float x, float y, float u, float v, float width, COLORREF c, float a)
	{
		dc->DrawLine({x,y}, {u,v}, Pen(c,a), width);
	}

	void StarLink(D2D1_POINT_2F start, D2D1_POINT_2F end, float width, COLORREF from, COLORREF to, float alpha)
	{
		if (from == to)
		{
			dc->DrawLine(start, end, Pen(from, alpha), width);
			return;
		}

		auto& brush = links[{from, to}];
		if (!brush)
		{
			const D2D1_GRADIENT_STOP stops[] = {{0, Color(from, 1)}, {1, Color(to, 1)}};
			Microsoft::WRL::ComPtr<ID2D1GradientStopCollection> ramp;
			if (FAILED(dc->CreateGradientStopCollection(stops, ARRAYSIZE(stops), &ramp))) return;
			if (FAILED(dc->CreateLinearGradientBrush(
				D2D1::LinearGradientBrushProperties(start, end), ramp.Get(), &brush))) return;
		}
		brush->SetStartPoint(start);
		brush->SetEndPoint(end);
		brush->SetOpacity(alpha);
		dc->DrawLine(start, end, brush.Get(), width);
	}

	void Glow(float x, float y, float rx, float ry, COLORREF c, float a)
	{
		if (a <= 0 || rx <= 0 || ry <= 0) return;
		auto& brush = halos[c];
		if (!brush)
		{
			const D2D1_GRADIENT_STOP stops[] = {
				{0, Color(c,1)}, {.22f, Color(c,.72f)}, {.53f, Color(c,.23f)},
				{.8f, Color(c,.04f)}, {1, Color(c,0)}
			};
			Microsoft::WRL::ComPtr<ID2D1GradientStopCollection> ramp;
			if (FAILED(dc->CreateGradientStopCollection(stops, ARRAYSIZE(stops), &ramp))) return;
			if (FAILED(dc->CreateRadialGradientBrush(
				D2D1::RadialGradientBrushProperties({x,y}, {0,0}, rx, ry), ramp.Get(), &brush))) return;
		}
		brush->SetCenter({x,y});
		brush->SetRadiusX(rx);
		brush->SetRadiusY(ry);
		brush->SetOpacity((std::min)(1.f,a));
		dc->FillEllipse(D2D1::Ellipse({x,y}, rx, ry), brush.Get());
	}

	void ClearColors() { halos.clear(); links.clear(); }
};

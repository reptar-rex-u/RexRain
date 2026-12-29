#pragma once

#include <gdiplus.h>
#include <dwmapi.h>
#include <cmath>
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "dwmapi.lib")

namespace Configure
{
	using namespace Gdiplus;
	constexpr int sliders[] = { IDC_SLIDER, IDC_SLIDER2, IDC_SLIDER_OPACITY, IDC_SLIDER_SPEED, IDC_SLIDER_SIZE };
	constexpr int switches[] = { IDC_CHECK_PAUSE_IDLE, IDC_CHECK_PAUSE_FULLSCREEN, IDC_CHECK_AUDIO,
		IDC_CHECK_ALLOW_HIDE, IDC_CHECK_WINDOW_SPLASH, IDC_CHECK_SIMPLE_SNOW, IDC_CHECK_MELT };
	constexpr int width = 1020;
	constexpr COLORREF blue = RGB(127,212,255);
	constexpr COLORREF light = RGB(241,247,255);
	constexpr COLORREF muted = RGB(169,191,221);
	constexpr COLORREF surface = RGB(11,22,44);

	Color Ink(COLORREF c, BYTE a = 255) { return Color(a,GetRValue(c),GetGValue(c),GetBValue(c)); }

	void Text(Graphics& g, const wchar_t* value, float x, float y, float size, COLORREF color,
		bool bold = false, bool right = false)
	{
		Font font(L"Segoe UI", size, bold ? FontStyleBold : FontStyleRegular, UnitPixel);
		SolidBrush brush(Ink(color));
		StringFormat format;
		format.SetAlignment(right ? StringAlignmentFar : StringAlignmentNear);
		format.SetLineAlignment(StringAlignmentCenter);
		g.DrawString(value,-1,&font,PointF(x,y),&format,&brush);
	}

	void Bar(Graphics& g, float x, float y, float w, float height, COLORREF c)
	{
		Pen pen(Ink(c),height);
		pen.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
		g.DrawLine(&pen,x,y,x+w,y);
	}

	void Dot(Graphics& g, float x, float y, float r, COLORREF c, BYTE a = 255)
	{
		SolidBrush brush(Ink(c,a));
		g.FillEllipse(&brush,x-r,y-r,2*r,2*r);
	}

	// Render each native control into its own back buffer. Windows keeps the
	// keyboard, mouse capture, slider range, and accessibility behavior.
	template<class Draw>
	void Paint(HWND hwnd, HDC target, float scale, Draw draw)
	{
		RECT rc{};
		GetClientRect(hwnd,&rc);
		if (!rc.right || !rc.bottom) return;
		Bitmap image(rc.right,rc.bottom,PixelFormat32bppPARGB);
		{
			Graphics g(&image);
			g.SetSmoothingMode(SmoothingModeAntiAlias);
			g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
			g.Clear(Ink(surface));
			g.ScaleTransform(scale,scale);
			draw(g,rc.right/scale,rc.bottom/scale);
		}
		Graphics output(target);
		output.DrawImage(&image,0,0);
	}

	void Layout(HWND hwnd, float& scale, bool stars)
	{
		MONITORINFO info{sizeof(info)};
		GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &info);
		const auto& work = info.rcWork;
		const int height = stars ? 742 : 602;
		scale = (std::min)({GetDpiForWindow(hwnd)/96.f,(work.right-work.left-40.f)/width,
			(work.bottom-work.top-76.f)/742.f});
		auto px = [scale](int v){ return int(v*scale+.5f); };
		RECT bounds{0,0,px(width),px(height)};
		AdjustWindowRectEx(&bounds,GetWindowLong(hwnd,GWL_STYLE),FALSE,GetWindowLong(hwnd,GWL_EXSTYLE));
		RECT old{};
		GetWindowRect(hwnd,&old);
		const int w = bounds.right-bounds.left, h = bounds.bottom-bounds.top;
		const int x = (std::clamp)(int((old.left+old.right-w)/2),int(work.left),int(work.right)-w);
		const int y = (std::clamp)(int(old.top+(old.bottom-old.top-h)/2),int(work.top),int(work.bottom)-h);
		SetWindowPos(hwnd,nullptr,x,y,w,h,SWP_NOACTIVATE|SWP_NOZORDER);
		auto place = [&](int id,int left,int top,int cw,int ch){
			SetWindowPos(GetDlgItem(hwnd,id),nullptr,px(left),px(top),px(cw),px(ch),SWP_NOZORDER|SWP_NOACTIVATE);
		};
		place(IDC_COMBO_SCENE,52,161,426,410);
		SendDlgItemMessage(hwnd,IDC_COMBO_SCENE,CB_SETITEMHEIGHT,0,px(33));
		SendDlgItemMessage(hwnd,IDC_COMBO_SCENE,CB_SETITEMHEIGHT,-1,px(44));
		for (int i=0;i<5;++i)
		{
			place(sliders[i],52,257+60*i,426,29);
			place(IDC_MIX_SLIDER+i,52+i*190,664,158,30);
			ShowWindow(GetDlgItem(hwnd,IDC_MIX_SLIDER+i),stars ? SW_SHOW : SW_HIDE);
		}
		place(IDC_BUTTON_SHOW_COLOR,52,534,426,40);
		for (int i=0;i<7;++i) place(switches[i],555,163+i*60,412,43);
		place(IDC_MIX_RESET,846,584,122,36);
		ShowWindow(GetDlgItem(hwnd,IDC_MIX_RESET),stars ? SW_SHOW : SW_HIDE);
		InvalidateRect(hwnd,nullptr,FALSE);
	}

	void Background(HWND hwnd,HDC dc,float scale,const Setting& s)
	{
		Paint(hwnd,dc,scale,[&](Graphics& g,float w,float h){
			LinearGradientBrush sky(PointF(0,0),PointF(0,162),Ink(RGB(24,53,101)),Ink(surface));
			sky.SetWrapMode(WrapModeTileFlipY);
			g.FillRectangle(&sky,0.f,0.f,w,160.f);
			// Fading threads of light across the open header.
			for (int i=0;i<62;++i)
			{
				Pen line(Ink(i<28 ? RGB(97,191,255) : RGB(158,146,255),BYTE(6+30*std::exp(-.045f*(i-25)*(i-25)))),1.45f);
				const float u = float(i);
				g.DrawBezier(&line,285.f,-65.f+u,545.f,196.f-u*1.6f,697.f,-53.f+u*3.5f,1040.f,14.f-u);
			}
			for (int i=0;i<92;++i)
				Dot(g,320.f+float(i*251%706),float(i*i*79%109),.55f+(i%5)*.17f,light,BYTE(62+i%7*27));
			Text(g,L"RexRain",49,57,40,light,true);
			Text(g,L"Settings",224,62,22,muted);
			Text(g,L"Scene",50,133,23,light,true);
			Text(g,L"Behavior",554,133,23,light,true);
			const int values[] = {s.MaxParticles,s.WindSpeed,s.Opacity,s.FallSpeed,s.ParticleSize};
			const wchar_t* labels[] = {L"Intensity",L"Wind",L"Opacity",L"Speed",L"Size"};
			for (int i=0;i<5;++i)
			{
				auto number = std::to_wstring(values[i]);
				if (i == 2) number += L"%";
				Text(g,labels[i],52,241.f+i*60,17,light);
				Text(g,number.c_str(),478,241.f+i*60,16,blue,true,true);
			}
			if (s.Scene == SceneType::Constellations)
			{
				Text(g,L"Star colors",50,601,22,light,true);
				const wchar_t* names[] = {s.ParticleColor==RGB(184,250,252) ? L"Cyan" : L"Primary",L"Violet",L"Gold",L"Blue",L"Rose"};
				for (int i=0;i<5;++i)
				{
					const float x = 52.f+i*190;
					const COLORREF c = i ? StarAccents[i-1] : s.ParticleColor;
					Dot(g,x+8,647,6,c);
					Text(g,names[i],x+21,646,16,light);
					Text(g,(std::to_wstring(s.StarColors[i])+L"%").c_str(),x+158,646,16,muted,true,true);
				}
				Text(g,L"Moving one slider balances the other colors automatically.",52,h-25,14,muted);
			}
		});
	}

	LRESULT CALLBACK Control(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR,DWORD_PTR context)
	{
		const auto& state = *reinterpret_cast<OptionsDialog*>(context);
		const int id = GetDlgCtrlID(hwnd);
		if (msg == WM_ERASEBKGND) return TRUE;
		if (msg == WM_PAINT || msg == WM_PRINTCLIENT)
		{
			PAINTSTRUCT ps{};
			HDC dc = msg == WM_PRINTCLIENT ? reinterpret_cast<HDC>(wp) : BeginPaint(hwnd,&ps);
			Paint(hwnd,dc,state.UiScale(),[&](Graphics& g,float w,float h){
				const bool active = GetFocus()==hwnd || GetPropW(hwnd,L"RexHover");
				const float y=h*.5f;
				wchar_t label[100]{};
				GetWindowTextW(hwnd,label,100);
				const bool mix = id>=IDC_MIX_SLIDER && id<IDC_MIX_SLIDER+5;
				if (mix || std::find(std::begin(sliders),std::end(sliders),id)!=std::end(sliders))
				{
					RECT thumb{};
					SendMessage(hwnd,TBM_GETTHUMBRECT,0,reinterpret_cast<LPARAM>(&thumb));
					const float pos=(thumb.left+thumb.right)*.5f / state.UiScale();
					const COLORREF c = !mix ? blue : id==IDC_MIX_SLIDER ? state.Values().ParticleColor : StarAccents[id-IDC_MIX_SLIDER-1];
					Bar(g,8,y,w-16,4,RGB(60,77,105));
					if (pos>8) Bar(g,8,y,pos-8,4,c);
					if (active) Dot(g,pos,y,13,c,70);
					Dot(g,pos,y,active ? 8.f : 6.5f,light);
				}
				else if (id==IDC_COMBO_SCENE || id==IDC_MIX_RESET || id==IDC_BUTTON_SHOW_COLOR)
				{
					const bool combo = id==IDC_COMBO_SCENE;
					const bool reset = id==IDC_MIX_RESET;
					if (combo) SendMessageW(hwnd,CB_GETLBTEXT,SendMessage(hwnd,CB_GETCURSEL,0,0),reinterpret_cast<LPARAM>(label));
					Bar(g,y,y,w-h,h-2,active ? light : RGB(32,54,87));
					const auto color = active ? surface : light;
					Text(g,label,reset ? 21.f : 22.f,y-1,combo ? 19.f : reset ? 15.f : 17.f,color,true);
					if (combo)
					{
						Pen pen(Ink(color),2.f);
						g.DrawLine(&pen,w-36,y-3,w-30,y+3);
						g.DrawLine(&pen,w-30,y+3,w-24,y-3);
					}
					else if (!reset)
					{
						Dot(g,w-27,y,11,muted);
						Dot(g,w-27,y,10,state.Values().ParticleColor);
					}
				}
				else
				{
					const bool on=SendMessage(hwnd,BM_GETCHECK,0,0)==BST_CHECKED;
					if (active) Bar(g,y,y,w-h,h-2,RGB(36,62,98));
					Text(g,label,15,y-1,17,light);
					Bar(g,w-53,y,23,24,on ? blue : RGB(65,81,109));
					Dot(g,w-(on ? 30.f : 53.f),y,9,on ? surface : light);
				}
			});
			if (msg == WM_PAINT) EndPaint(hwnd,&ps);
			return 0;
		}
		if (msg == WM_MOUSEMOVE && !GetPropW(hwnd,L"RexHover"))
		{
			TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,hwnd,0};
			TrackMouseEvent(&track);
			SetPropW(hwnd,L"RexHover",hwnd);
			InvalidateRect(hwnd,nullptr,FALSE);
		}
		if (msg == WM_MOUSELEAVE || msg == WM_NCDESTROY) RemovePropW(hwnd,L"RexHover");
		if (msg==WM_MOUSELEAVE || msg==WM_SETFOCUS || msg==WM_KILLFOCUS || msg==BM_SETCHECK ||
			msg==TBM_SETPOS || msg==CB_SETCURSEL || msg==WM_LBUTTONUP || msg==WM_KEYUP)
			InvalidateRect(hwnd,nullptr,FALSE);
		return DefSubclassProc(hwnd,msg,wp,lp);
	}

	void MenuItem(const DRAWITEMSTRUCT& item,float scale)
	{
		if (item.itemID == UINT(-1)) return;
		wchar_t label[100]{};
		SendMessageW(item.hwndItem,CB_GETLBTEXT,item.itemID,reinterpret_cast<LPARAM>(label));
		Graphics g(item.hDC);
		g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
		const auto& r=item.rcItem;
		const bool selected=(item.itemState & ODS_SELECTED)!=0;
		SolidBrush bg(Ink(selected ? light : surface));
		g.FillRectangle(&bg,r.left,r.top,r.right-r.left,r.bottom-r.top);
		Text(g,label,r.left+14*scale,(r.top+r.bottom)*.5f,16*scale,selected ? surface : light,selected);
	}
}

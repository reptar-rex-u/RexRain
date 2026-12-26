#pragma once

#include <wrl.h>
#include <d3d11_2.h>
#include <dxgi1_3.h>
#include <d2d1_3.h>

class GraphicsDevice
{
public:
	static GraphicsDevice& Get();

	HRESULT EnsureCreated();
	void Shutdown();

	ID3D11Device* D3d() const { return Direct3dDevice.Get(); }
	IDXGIDevice* Dxgi() const { return DxgiDevice.Get(); }
	IDXGIFactory2* Factory() const { return DxFactory.Get(); }
	ID2D1Factory2* D2Factory() const { return D2dFactory.Get(); }
	ID2D1Device1* D2Device() const { return D2dDevice.Get(); }

private:
	GraphicsDevice() = default;
	Microsoft::WRL::ComPtr<ID3D11Device> Direct3dDevice;
	Microsoft::WRL::ComPtr<IDXGIDevice> DxgiDevice;
	Microsoft::WRL::ComPtr<IDXGIFactory2> DxFactory;
	Microsoft::WRL::ComPtr<ID2D1Factory2> D2dFactory;
	Microsoft::WRL::ComPtr<ID2D1Device1> D2dDevice;
};

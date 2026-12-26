#include "GraphicsDevice.h"

using Microsoft::WRL::ComPtr;

GraphicsDevice& GraphicsDevice::Get()
{
	static GraphicsDevice instance;
	return instance;
}

HRESULT GraphicsDevice::EnsureCreated()
{
	if (Direct3dDevice) return S_OK;

	HRESULT hr = D3D11CreateDevice(
		nullptr,
		D3D_DRIVER_TYPE_HARDWARE,
		nullptr,
		D3D11_CREATE_DEVICE_BGRA_SUPPORT,
		nullptr, 0,
		D3D11_SDK_VERSION,
		Direct3dDevice.GetAddressOf(),
		nullptr,
		nullptr);
	if (FAILED(hr)) return hr;

	hr = Direct3dDevice.As(&DxgiDevice);
	if (FAILED(hr)) return hr;

	hr = CreateDXGIFactory2(0, __uuidof(DxFactory), reinterpret_cast<void**>(DxFactory.GetAddressOf()));
	if (FAILED(hr)) return hr;

	D2D1_FACTORY_OPTIONS options = {};
#ifdef _DEBUG
	options.debugLevel = D2D1_DEBUG_LEVEL_INFORMATION;
#endif
	hr = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, options, D2dFactory.GetAddressOf());
	if (FAILED(hr)) return hr;

	hr = D2dFactory->CreateDevice(DxgiDevice.Get(), D2dDevice.GetAddressOf());
	return hr;
}

void GraphicsDevice::Shutdown()
{
	D2dDevice.Reset();
	D2dFactory.Reset();
	DxFactory.Reset();
	DxgiDevice.Reset();
	Direct3dDevice.Reset();
}

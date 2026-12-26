#include "AudioMeter.h"

#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <endpointvolume.h>
#include <cmath>

#pragma comment(lib, "ole32.lib")

namespace
{
	IAudioMeterInformation* gMeter = nullptr;
}

AudioMeter& AudioMeter::Get()
{
	static AudioMeter instance;
	return instance;
}

void AudioMeter::EnsureInit()
{
	if (initialized) return;
	initialized = true;

	IMMDeviceEnumerator* enumerator = nullptr;
	if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
		__uuidof(IMMDeviceEnumerator), reinterpret_cast<void**>(&enumerator))))
	{
		return;
	}

	IMMDevice* device = nullptr;
	if (SUCCEEDED(enumerator->GetDefaultAudioEndpoint(eRender, eConsole, &device)))
	{
		device->Activate(__uuidof(IAudioMeterInformation), CLSCTX_ALL, nullptr, reinterpret_cast<void**>(&gMeter));
		device->Release();
	}
	enumerator->Release();
}

void AudioMeter::Tick()
{
	EnsureInit();
	if (!gMeter)
	{
		level *= 0.9f;
		return;
	}
	float peak = 0.0f;
	if (SUCCEEDED(gMeter->GetPeakValue(&peak)))
	{
		level = level * 0.65f + peak * 0.35f;
	}
}

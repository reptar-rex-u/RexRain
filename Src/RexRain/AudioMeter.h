#pragma once

class AudioMeter
{
public:
	static AudioMeter& Get();
	void Tick();
	float Level() const { return level; } // 0..1

private:
	AudioMeter() = default;
	float level = 0.0f;
	bool initialized = false;
	void EnsureInit();
};

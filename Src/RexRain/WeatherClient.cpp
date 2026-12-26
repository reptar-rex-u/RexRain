#include "WeatherClient.h"

#include <windows.h>
#include <winhttp.h>
#include <string>
#include <cstdlib>
#include <thread>

#pragma comment(lib, "winhttp.lib")

WeatherClient& WeatherClient::Get()
{
	static WeatherClient instance;
	return instance;
}

namespace
{
	bool HttpGet(const wchar_t* host, const wchar_t* path, std::string& body)
	{
		body.clear();
		HINTERNET session = WinHttpOpen(L"RexRain/1.1", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
			WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
		if (!session) return false;
		WinHttpSetTimeouts(session, 4000, 4000, 4000, 4000);

		HINTERNET connect = WinHttpConnect(session, host, INTERNET_DEFAULT_HTTPS_PORT, 0);
		if (!connect)
		{
			WinHttpCloseHandle(session);
			return false;
		}

		HINTERNET request = WinHttpOpenRequest(connect, L"GET", path, nullptr,
			WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
		if (!request)
		{
			WinHttpCloseHandle(connect);
			WinHttpCloseHandle(session);
			return false;
		}

		BOOL ok = WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
			WINHTTP_NO_REQUEST_DATA, 0, 0, 0);
		if (ok) ok = WinHttpReceiveResponse(request, nullptr);

		if (ok)
		{
			DWORD avail = 0;
			while (WinHttpQueryDataAvailable(request, &avail) && avail > 0)
			{
				std::string chunk(avail, '\0');
				DWORD read = 0;
				if (!WinHttpReadData(request, chunk.data(), avail, &read) || read == 0) break;
				chunk.resize(read);
				body += chunk;
				if (body.size() > 64 * 1024) break;
			}
		}

		WinHttpCloseHandle(request);
		WinHttpCloseHandle(connect);
		WinHttpCloseHandle(session);
		return ok && !body.empty();
	}

	bool ExtractNumberAfter(const std::string& json, const char* key, double& out)
	{
		const auto pos = json.find(key);
		if (pos == std::string::npos) return false;
		size_t i = pos + strlen(key);
		while (i < json.size() && (json[i] == '"' || json[i] == ':' || json[i] == ' ')) ++i;
		char* end = nullptr;
		out = strtod(json.c_str() + i, &end);
		return end != json.c_str() + i;
	}

	SceneType SceneFromWeatherCode(int code)
	{
		if (code == 0) return SceneType::Pollen;
		if (code <= 3) return SceneType::Fog;
		if (code == 45 || code == 48) return SceneType::Fog;
		if (code >= 51 && code <= 57) return SceneType::Drizzle;
		if (code >= 61 && code <= 67) return SceneType::Rain;
		if (code >= 71 && code <= 77) return SceneType::Snow;
		if (code >= 80 && code <= 82) return SceneType::Storm;
		if (code >= 85 && code <= 86) return SceneType::Snow;
		if (code >= 95) return SceneType::Thunderstorm;
		return SceneType::Rain;
	}
}

bool WeatherClient::FetchOnce()
{
	std::string geo;
	if (!HttpGet(L"ipapi.co", L"/json/", geo))
	{
		if (!HttpGet(L"ipinfo.io", L"/json", geo)) return false;
	}

	double lat = 0, lon = 0;
	if (!ExtractNumberAfter(geo, "\"latitude\"", lat) || !ExtractNumberAfter(geo, "\"longitude\"", lon))
	{
		// ipinfo uses "loc": "lat,lon"
		const auto loc = geo.find("\"loc\"");
		if (loc == std::string::npos) return false;
		const auto colon = geo.find(':', loc);
		const auto q1 = geo.find('"', colon);
		const auto q2 = geo.find('"', q1 + 1);
		if (q1 == std::string::npos || q2 == std::string::npos) return false;
		const std::string pair = geo.substr(q1 + 1, q2 - q1 - 1);
		const auto comma = pair.find(',');
		if (comma == std::string::npos) return false;
		lat = atof(pair.c_str());
		lon = atof(pair.c_str() + comma + 1);
	}

	wchar_t path[256];
	swprintf_s(path, L"/v1/forecast?latitude=%.4f&longitude=%.4f&current=weather_code,wind_speed_10m", lat, lon);
	std::string forecast;
	if (!HttpGet(L"api.open-meteo.com", path, forecast)) return false;

	double code = 0, wind = 0;
	if (!ExtractNumberAfter(forecast, "\"weather_code\"", code)) return false;
	ExtractNumberAfter(forecast, "\"wind_speed_10m\"", wind);

	WeatherSnapshot next;
	next.valid = true;
	next.weatherCode = static_cast<int>(code);
	next.windKmh = static_cast<float>(wind);
	next.suggestedScene = SceneFromWeatherCode(next.weatherCode);
	int windSlider = static_cast<int>(wind / 8.0f);
	if (windSlider > 5) windSlider = 5;
	next.suggestedWind = windSlider;
	{
		std::lock_guard<std::mutex> lock(snapshotMutex);
		snapshot = next;
	}
	return true;
}

void WeatherClient::Tick()
{
	const unsigned long long now = GetTickCount64();
	if (lastFetchMs != 0 && now - lastFetchMs < 15ull * 60ull * 1000ull) return;
	if (fetching.exchange(true)) return;
	lastFetchMs = now;
	std::thread([this]()
	{
		FetchOnce();
		fetching = false;
	}).detach();
}

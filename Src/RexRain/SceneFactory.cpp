#include "Scene.h"
#include "RainScene.h"
#include "SnowScene.h"
#include "AmbientScenes.h"

AmbientScene* CreateScene(const SceneType type)
{
	switch (type)
	{
	case SceneType::Rain:
	case SceneType::Drizzle:
	case SceneType::Storm:
	case SceneType::Sleet:
	case SceneType::Hail:
	case SceneType::Thunderstorm:
	case SceneType::Rainbow:
		return new RainScene(type);
	case SceneType::Snow:
		return new SnowScene();
	case SceneType::AutoTime:
	case SceneType::AutoSeason:
	case SceneType::Holiday:
	case SceneType::FollowWeather:
		return new CompositeScene(type);
	default:
		return new ParticleScene(type);
	}
}

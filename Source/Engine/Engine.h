#pragma once

#include <string>

#ifdef _DEBUG
constexpr bool DEBUG = true;
constexpr bool NDEBUG = !DEBUG;
#else
constexpr bool DEBUG = false;
constexpr bool NDEBUG = !DEBUG;
#endif


#ifdef _DEBUG
constexpr bool ANY_DEBUG = true;
#else
#ifdef _FASTDEBUG
constexpr bool ANY_DEBUG = true;
#else
constexpr bool ANY_DEBUG = false;
#endif
#endif


namespace CommonUtilities {
	class Window;
}
class Renderer;
class AssetLibrary;
class DebugConsole;
class AudioManager;
class PhysicsWorld;
class ComponentRegistry;
class AnimationManager;
class GraphicsCommandList;

class GameBase
{
public:
	virtual ~GameBase() = default;
	virtual void OnInit() = 0;
	virtual void OnUpdate() = 0;
	virtual void OnFixedUpdate() = 0;
	virtual void OnRender(GraphicsCommandList& inoutCommandList) = 0;
	virtual void OnDestroy() = 0;
};

struct EngineDesc
{
	std::string title = "Title";
	int x = 0;
	int y = 0;
	int width = 1280;
	int height = 720;
	bool fullscreen = false;
	bool vsync = false;
};

class Engine
{
public:
	static Renderer* renderer;
	static CommonUtilities::Window* window;
	static PhysicsWorld* physicsWorld;
	static AssetLibrary* assetLibrary;
	static AudioManager* audioManager;
	static AnimationManager* animationManager;
	static DebugConsole* debugConsole;
	static ComponentRegistry* componentRegistry;

	//also static?
	bool Init(const EngineDesc& aEngineDesc, GameBase* aGame);
	void Run();
	void Cleanup();
private:
	GameBase* myGame;
};


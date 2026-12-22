#pragma once
#include <string>
#include <vector>

#include <Engine.h>
#include <Renderer/RHI/Objects/Camera.h>
#include "FreeCameraController.h"
#include <Renderer/UI/UILoader.h>


class Scene;

struct NamePath
{
	std::string name;
	std::string path;
};

class Game : public GameBase
{
public:
	Game();
	~Game() override;
	void OnInit() override;
	void OnUpdate() override;
	void OnFixedUpdate() override;
	void OnRender(GraphicsCommandList& inoutCommandList) override;
	void OnDestroy() override;
private:

	void RegisterComponents();

	void LoadLevelNamePaths(std::vector<NamePath>& outLevels);
	void LoadLevel(std::string& aLevelName);
	void ListPaths(); //DEBUGGING CONSOLE
	//void Spawn(const std::string& aThing);

	void LoadTestScene();

	std::unique_ptr<Scene> myScene;
	std::unique_ptr<Scene> myLoadingScene;

	Camera myFreeCam;
	FreeCameraController myCamController;

	//PlayerCamera myPlayerCamera;
	bool myShouldBeFreeCam;
	bool myUglyDebugPlsRedo = false;
	std::vector<NamePath> myLevels;
};
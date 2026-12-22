#include <Engine.pch.h>
#include "Engine.h"
#include <Config/Config.h>
#include <Input.h>

#include <Renderer/Renderer.h>
#include <ResourceSystem/AssetLibrary.h>
#include <ThirdParty/ImGui/imgui.h>
#include <ThirdParty/ImGui/imgui_impl_win32.h>
#include <ThirdParty/ImGui/imgui_impl_dx11.h>
#include <Window.h>
#include <WindowsWindow.h>
#include <ThreadPool.h>
#include <FileWatcher/FileWatcher.h>
#include <Timer.h>
#include <GameTime.h>
#include <Renderer/RHI/GraphicsCommandList.h>
#include <Renderer/UI/UILoader.h>

#include <Physics/PhysicsWorld.h>

#include <Audio/AudioManager.h>
#include <Scene/Animation/AnimationManager.h>
#include <DebugConsole/DebugConsole.h>

#include <Scene/CustomComponentRegistry.h>
#include <CommonUtilities/Logger.h>

using namespace CommonUtilities;
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

bool Win32ProcHandlerCallback(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
	{
		return true;
	}
	//ImGuiIO& io = ImGui::GetIO();
	//bool mouse = io.WantCaptureMouse;
	//bool keyboard = io.WantCaptureKeyboard;

	//return mouse || keyboard;
	return false;
}

Renderer* Engine::renderer = nullptr;
Window* Engine::window = nullptr;
PhysicsWorld* Engine::physicsWorld = nullptr;
AssetLibrary* Engine::assetLibrary = nullptr;
AudioManager* Engine::audioManager = nullptr;
AnimationManager* Engine::animationManager = nullptr;
DebugConsole* Engine::debugConsole = nullptr;
ComponentRegistry* Engine::componentRegistry = nullptr;


bool Engine::Init(const EngineDesc& aEngineDesc, GameBase* aGame)
{
	// Game
	if (!aGame)
	{
		return false;
	}
	myGame = aGame;


	Config::Get().Init();

	// Window
	WindowDesc windowDesc;
	windowDesc.title = aEngineDesc.title;
	windowDesc.width = aEngineDesc.width;
	windowDesc.height = aEngineDesc.height;
	windowDesc.fullscreen = aEngineDesc.fullscreen;

	Config::GetOrAdd("title", windowDesc.title);
	Config::GetOrAdd("width", windowDesc.width);
	Config::GetOrAdd("height", windowDesc.height);
	Config::GetOrAdd("fullscreen", windowDesc.fullscreen);
	bool vsync = aEngineDesc.vsync;
	Config::GetOrAdd("vsync", vsync);

	window = Window::Create(windowDesc);

	// Renderer
	{
	    renderer = new Renderer();
		auto size = window->GetScreenSize();
		int width = windowDesc.width > 0 ? windowDesc.width : size.x;
		int height = windowDesc.height > 0 ? windowDesc.height : size.y;
		renderer->Init(window->GetNativeHandle(), width, height);
	}

	// Physics world
    physicsWorld = new PhysicsWorld();
    PhysicsWorldDescription pwd;
    physicsWorld->Init(pwd, renderer);

	// AudioManager
	audioManager = new AudioManager();
	audioManager->Init();

	// AnimationManager
	animationManager = new AnimationManager();

	//AssetLibrary
	assetLibrary = new AssetLibrary();


	debugConsole = new DebugConsole();


	componentRegistry = new ComponentRegistry();


	// ImGui
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls

	if (window->GetType() == WindowType::Win32)
	{
		WindowsWindow* win = static_cast<WindowsWindow*>(window);
		ImGui_ImplWin32_Init(win->GetHwnd());
		win->SetInputCallback(Win32ProcHandlerCallback);
	}

	return window != nullptr;
}


void Engine::Run()
{
	//init other stuff
	InputState::globalInputState = new InputState(); //unique ptr?
	window->SetInputState(InputState::globalInputState);



	ThreadPool::Init();

	FileWatcher::Get().StartWatch();

	bool forceAssetConvertion = Config::GetArgsParser().GetFlag("-fac");
	auto load = ThreadPool::Enqueue([=]() {AssetExporter::ConvertAssets(forceAssetConvertion); });



	GraphicsCommandList commandList;
	renderer->GetRHI().CreateCommandList("Default", commandList);
	renderer->GetRHI().InitImGuiDX11(ImGui_ImplDX11_Init); //what? Im gui needs to be on the correct context, i.e. main command list that draw to back buffer
	bool show_another_window = DEBUG;

	window->SetFileDropCallback([](Vector2i p, std::vector<std::string> f) {
		std::stringstream ss;
		ss << "Files dropped at :" << p << "\n";
		for (size_t i = 0; i < f.size(); i++)
		{
			ss << " - " << f[i] << "\n";
		}
		LOG(ss.str());
		});


	Timer timer;
	Time::SetTimeScale(1.0f);
	Time::SetFixedDeltaTime(1.f / 60.f);

	//////////////////////////
	// splash screens
	//


	if(NDEBUG)
	{
		std::string splashPaths[] =
		{
			"Logos/T_TGASplashLogo_2048x1024_C.dds",
			"Logos/T_FullHouseSplashLogo_2048x1024_C.dds"
		};
		int length = sizeof(splashPaths) / sizeof(splashPaths[0]);
		std::vector<Texture> splashes;
		for (int i = 0; i < length; i++)
		{
			Texture splashTex;
			std::filesystem::path texPath = Config::ResolveDataPath(splashPaths[i]);
			if (renderer->LoadTextureFromFile(texPath, splashTex))
			{
				splashes.push_back(splashTex);
			}
			else
			{
				LOG("Failed to load splash texture: {}", texPath.generic_string());
			}
		}

		float time = 0;
		int splashIndex = 0;
		while (!window->ShouldClose())
		{
			timer.Update();
			window->ProcessSystemEvents();
			time += Time::GetDeltaTime();

			renderer->Begin();
			commandList.ResetCommandList();

			if (splashIndex < splashes.size())
			{
				std::vector<Texture> tempTextures{ splashes[splashIndex] };
				renderer->DrawTexture(commandList, tempTextures);
			}

			commandList.FinishCommandList();
			renderer->ExecuteCommandList(commandList);
			renderer->Present();


			if (Input::IsKeyPressed(KeyCode::Escape))
			{
				break;
			}

			if (time > 3.f)
			{
				time = 0;
				splashIndex++;
				if (splashIndex >= splashes.size())
				{
					break;
				}
			}
		}
	}



	//debugConsole->
	assert(debugConsole);


	bool drawPhysics = ANY_DEBUG;
	bool showFPS = ANY_DEBUG;
	debugConsole->BindVariable<bool>("bloom", &renderer->DebugDrawSettings.doBloom);
	debugConsole->BindVariable<bool>("tonemap", &renderer->DebugDrawSettings.doTonemap);
	debugConsole->BindVariable<bool>("frustum_culling", &renderer->DebugDrawSettings.doCulling);
	debugConsole->BindVariable<bool>("ssao", &renderer->DebugDrawSettings.doSSAO);
	debugConsole->BindVariable<bool>("hud", &renderer->DebugDrawSettings.doHUD);

	debugConsole->BindVariable<bool>("freeze_camera", &renderer->DebugDrawSettings.freezeCamera);
	debugConsole->BindVariable<bool>("light_bounds", &renderer->DebugDrawSettings.drawLights);
	debugConsole->BindVariable<bool>("auto_instancing", &renderer->DebugDrawSettings.doAutoInstancing);
	debugConsole->BindVariable<bool>("draw_physics", &drawPhysics);
	debugConsole->BindVariable<bool>("show_fps", &showFPS);
	debugConsole->BindFunction("convert_assets", &AssetExporter::ConvertAssets);

	load.wait();
	
	myGame->OnInit();
	float lag = 0.0f;
	timer.Update();
	while (!window->ShouldClose())
	{

		timer.Update();

		window->ProcessSystemEvents();

		if (ANY_DEBUG && Input::IsKeyPressed(KeyCode::Escape))
		{
			break;
		}
		static bool acceptFileDrops = false;
		if (ANY_DEBUG && Input::IsKeyPressed(KeyCode::K))
		{
			acceptFileDrops = !acceptFileDrops;
			window->SetAcceptFileDrop(acceptFileDrops);
		}

		FileWatcher::Get().SyncEvents();
		ImGui_ImplDX11_NewFrame();
		ImGui_ImplWin32_NewFrame();
		ImGui::NewFrame();

		Input::SetBlockKeyboardInput(ImGui::GetIO().WantCaptureKeyboard);
		Input::SetBlockMouseInput(ImGui::GetIO().WantCaptureMouse);
		//ImGui::ShowDemoWindow(); // Show demo window! :)

		commandList.ResetCommandList();
		renderer->Begin();
		debugConsole->Update();
		audioManager->Update();
		//InventoryUpdate For Changing ScreenSize mid runtime
		myGame->OnUpdate();


		if (Time::GetFixedDeltaTime() != 0.0f)
		{
			lag += timer.GetDeltaTime();
		}

		int loops = 0;
		while (Time::GetFixedDeltaTime() != 0.0f && lag >= Time::GetFixedDeltaTime())
		{
			physicsWorld->Update(Time::GetFixedDeltaTime());
			myGame->OnFixedUpdate();
			lag -= Time::GetFixedDeltaTime();
			if (loops++ > 5)
			{
				lag = 0;
				break;
			}
		}



		if(showFPS)
		{
			static float timefps = 0;
			static int fps = 0;
			static int frames = 0;
			static int framesNow = 0;
			frames++; //total frames
			fps++;
			timefps += Time::GetDeltaTime();
			if (timefps >= 1.0f)
			{
				timefps = 0;
				framesNow = fps;
				fps = 0;
			}
			ImGui::SetNextWindowPos({ 2, 2 });
			ImGui::Begin("##FPSWindow", &showFPS, ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs);
			ImGui::SetWindowSize({ 100, 500 });
			ImGui::SetWindowFontScale(2.f);
			ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(0, 255, 0, 255));
			ImGui::Text("%d", framesNow);
			ImGui::PopStyleColor();
			ImGui::End();
		}


		if(ANY_DEBUG)
		{
			if (drawPhysics)
			{
				physicsWorld->DebugDraw(renderer);
			}


			if (show_another_window)
			{
				ImGui::Begin("Another Window", &show_another_window);   // Pass a pointer to our bool variable (the window will have a closing button that will clear the bool when clicked)
				//ImGui::Text("FPS(kinda..) %d", framesNow);

				ImGui::Checkbox("Draw Bounding Spheres", &renderer->DebugDrawSettings.drawBounds);
				ImGui::Checkbox("Draw Light", &renderer->DebugDrawSettings.drawLights);
				ImGui::Checkbox("Do Cull", &renderer->DebugDrawSettings.doCulling); //should not be DEbugDraw thing
				ImGui::Checkbox("Do Bloom", &renderer->DebugDrawSettings.doBloom);
				ImGui::Checkbox("Do Auto Instancing", &renderer->DebugDrawSettings.doAutoInstancing);
				ImGui::Checkbox("Do SSAO", &renderer->DebugDrawSettings.doSSAO);
				if (ImGui::Checkbox("Accept File Drops", &acceptFileDrops))
				{
					window->SetAcceptFileDrop(acceptFileDrops);
				}

				if (ImGui::Button("Close Me"))
					show_another_window = false;
				ImGui::End();
			}
			
			if (Input::IsKeyPressed(KeyCode::F1))
			{
				show_another_window = !show_another_window;
			}
			

		}

		myGame->OnRender(commandList);

		commandList.SetRenderTarget(renderer->GetRHI().GetBackBuffer());



		commandList.FinishCommandList();
		renderer->ExecuteCommandList(commandList);

		renderer->GetRHI().SetRenderTarget(renderer->GetRHI().GetBackBuffer());
		ImGui::Render();
		ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

		renderer->Present();

	}

	myGame->OnDestroy();
	delete myGame;
	myGame = nullptr;

	ThreadPool::Exit();


	ImGui_ImplDX11_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();

	FileWatcher::Get().StopWatch();
	delete InputState::globalInputState;

	
	Cleanup();

}

void Engine::Cleanup()
{
	delete renderer;
	delete window;
	delete physicsWorld;
	delete assetLibrary;
}

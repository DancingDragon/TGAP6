#include "Game.h"

#include <filesystem>
#include <GameTime.h>
#include <Input.h>
#include <Logger.h>
#include <PerfProf.h>
#include <ThreadPool.h>
#include <Window.h>
#include <WindowsWindow.h>
#include <CommonUtilities/Timer.h>
#include <Config/Config.h>
#include <DebugConsole/DebugConsole.h>
#include <FileWatcher/FileWatcher.h>
#include <Physics/PhysicsWorld.h>

#include "StringHelpers.h"

#include <Renderer/Materials/Material.h>
#include <Renderer/RHI/Objects/Mesh.h>
#include <Renderer/RHI/Objects/Texture.h>
#include <Renderer/Renderer.h>

#include <ResourceSystem/AssetLibrary.h>
#include <ResourceSystem/LevelImporter.h>
#include <ResourceSystem/ModelLoader.h>

#include <Audio/AudioManager.h>

#include <Scene/Entity.h>
#include <Scene/Scene.h>
#include <Scene/EngineComponents/Animator.h>
#include <Scene/EngineComponents/Geometry.h>
#include <Scene/EngineComponents/Light.h>
#include <Scene/EngineComponents/MiscComponents.h>
#include <Scene/EngineComponents/Rigidbody.h>

#include <ThirdParty/ImGui/imgui.h>
#include <ThirdParty/ImGui/imgui_impl_dx11.h>
#include <ThirdParty/ImGui/imgui_impl_win32.h>

#include <Scene/CustomComponentRegistry.h>
#include "Components/Spinning.h"
#include "Components/Manager/EnemyManager.h"
#include "Components/Actor/Enemy/EnemiesController/EnemyCrabController.h"
#include "Components/Actor/Enemy/EnemiesController/EnemyMutateController.h"
#include "Components/Actor/Enemy/EnemiesController/EnemyCultistController.h"
#include "Components/Actor/NavmeshActor.h"
#include "Scene/EngineComponents/AnimationController.h"
#include <Components/PickUp.h>
#include <resourceSystem/AssetExporter.h>

#include "Components/Actor/Player/PlayerStats.h"
#include "Components/Actor/Enemy/EnemyStats.h"
#include <Defines.h>
#include <Misc/MeshEffect.h>
#include <Components/Trigger.h>
#include <Renderer/Particles/ParticleSystem.h>
#include <MarioController.h>
#include <ThirdParty/Box3D/box3d.h>
#include <Engine/Physics/Box3DTranslations.h>

using namespace ahh;
using namespace CommonUtilities;


EntityHandle locDirLight;
EntityHandle locSpotLight;
EntityHandle locPointLight;
EntityHandle locTGAbro;
EntityHandle locFrustum;
std::shared_ptr<MaterialInstance> locMaterial;
std::shared_ptr<Mesh> locBallMesh;


Game::Game()
{};
Game::~Game() = default;



void Game::LoadLevelNamePaths(std::vector<NamePath>& outLevels)
{ 
	Engine::window->GetScreenSize();
	auto path = Config::ResolveDataPath("");
	for (const auto& entry : std::filesystem::recursive_directory_iterator(path))
	{
		std::filesystem::path outfilename = entry.path();
		std::string outfilename_str = outfilename.string();

		if (!entry.is_regular_file())
		{
			continue;
		}
		if (entry.path().extension().generic_string().find("json") == std::string::npos)
		{
			continue;
		}
		if (entry.path().filename().generic_string().starts_with("LV_"))
		{
			std::string name = entry.path().stem().generic_string().substr(3);
			CommonUtilities::str::ToLower(name);
			outLevels.push_back({ name, entry.path().generic_string() });
			Engine::debugConsole->AddLevel(name.c_str());
		}
		if (entry.path().filename().generic_string().starts_with("Gym_"))
		{
			std::string name = entry.path().stem().generic_string().substr(4);
			CommonUtilities::str::ToLower(name);
			outLevels.push_back({ name, entry.path().generic_string() });
			Engine::debugConsole->AddLevel(name.c_str());
		}
	}
	LevelImporter::myLevels.clear();
	for (auto& [name, levelpath] : myLevels)
		LevelImporter::myLevels[name] = levelpath;
}

void Game::LoadLevel(std::string& aLevelName)
{
	bool match = false;
	CommonUtilities::str::ToLower(aLevelName);

	if (aLevelName == "dev")
	{
		myScene->ClearEntities();
		LoadTestScene();
		return;
	}



	std::string levelpath;
	for (auto& [name, path] : myLevels)
	{
		if (name == aLevelName)
		{
			levelpath = path;
			match = true;
			break;
		}
	}
	if (match)
	{
		myScene->ClearEntities();
		LevelImporter::LoadLevel(levelpath, *myScene);
	}

}

void Game::ListPaths()
{
	for (auto& thing : myLevels)
	{
		Engine::debugConsole->Println(thing.name);
	}
}


void Game::LoadTestScene()
{
	Renderer& renderer = *Engine::renderer;
	myShouldBeFreeCam = true;
	std::shared_ptr<Mesh> cubeMesh = std::make_shared<Mesh>();
	std::shared_ptr<Mesh> sphereMesh = std::make_shared<Mesh>();
	std::shared_ptr<Mesh> quadMesh = std::make_shared<Mesh>();

	ModelLoader::Get().LoadCube(*cubeMesh);
	ModelLoader::Get().LoadSphere(*sphereMesh);
	ModelLoader::Get().LoadPlane(*quadMesh);

	std::shared_ptr<Mesh> dragonMesh = Engine::assetLibrary->GetAsset<Mesh>("Data/Meshes/SM_Dragon.fbx");
	std::shared_ptr<Mesh> chestMesh = Engine::assetLibrary->GetAsset<Mesh>("Data/Meshes/sm_chest.fbx");
	std::shared_ptr<Mesh> colorCheckerMesh = Engine::assetLibrary->GetAsset<Mesh>("Data/Meshes/SM_Color_Checker.fbx");

	std::shared_ptr<Texture> texTgaBro = Engine::assetLibrary->GetAsset<Texture>("Data/Textures/T_TGA_Bro_C.dds");
	std::shared_ptr<Texture> texTgaBroN = Engine::assetLibrary->GetAsset<Texture>("Data/Textures/T_TGA_Bro_N.dds");
	std::shared_ptr<Texture> texTgaBroM = Engine::assetLibrary->GetAsset<Texture>("Data/Textures/T_TGA_Bro_M.dds");
	std::shared_ptr<Texture> floorTexture = Engine::assetLibrary->GetAsset<Texture>("Data/Textures/T_Marble_Tiles_C.dds");
	std::shared_ptr<Texture> floorTextureN = Engine::assetLibrary->GetAsset<Texture>("Data/Textures/T_Marble_Tiles_N.dds");
	std::shared_ptr<Texture> floorTextureM = Engine::assetLibrary->GetAsset<Texture>("Data/Textures/T_Marble_Tiles_ORM.dds");
	std::shared_ptr<Texture> chestTexture = Engine::assetLibrary->GetAsset<Texture>("Data/Textures/T_Chest_C.dds");
	std::shared_ptr<Texture> chestTextureN = Engine::assetLibrary->GetAsset<Texture>("Data/Textures/T_Chest_N.dds");
	std::shared_ptr<Texture> chestTextureM = Engine::assetLibrary->GetAsset<Texture>("Data/Textures/T_Chest_M.dds");
	std::shared_ptr<Texture> colorCheckerTexture = Engine::assetLibrary->GetAsset<Texture>("Data/Textures/T_Color_Checker_C.dds");
	std::shared_ptr<Texture> colorCheckerTextureN = Engine::assetLibrary->GetAsset<Texture>("Data/Textures/T_Color_Checker_N.dds");
	std::shared_ptr<Texture> colorCheckerTextureM = Engine::assetLibrary->GetAsset<Texture>("Data/Textures/T_Color_Checker_M.dds");
	std::shared_ptr<Texture> defaultTexture = Engine::assetLibrary->GetAsset<Texture>("Data/Textures/T_Default_C.dds");
	std::shared_ptr<Texture> defaultTextureN = Engine::assetLibrary->GetAsset<Texture>("Data/Textures/T_Default_N.dds");
	std::shared_ptr<Texture> defaultTextureM = Engine::assetLibrary->GetAsset<Texture>("Data/Textures/T_Default_M.dds");

	{
		EntityHandle entity = myScene->CreateEntity();
		locDirLight = entity;
		ComponentHandle<Light> lightHandle = entity->AddComponent<Light>();
		Light& light = *lightHandle.Get();
		light.type = LightType::Directional;
		light.direction = -Vector3f::one.GetNormalized();
		light.intensity = 10.5f;
		light.innerCone = 0.f;
		light.outerCone = 0.99f;
		light.numCascades = 4;
		light.color = { 1.0f,.5f,0.5f };
		renderer.GetRHI().CreateDepthStencil("DirLight0", { 4096,4096 }, lightHandle->shadowMap);
	}

	{
		EntityHandle entity = myScene->CreateEntity();
		locSpotLight = entity;
		Light& light = *entity->AddComponent<Light>().Get();
		light.type = LightType::Spot;
		light.position = Vector3f{ -250,600,200 };
		light.direction = (-light.position).GetNormalized();
		light.intensity = 500000.f;
		light.innerCone = 55 * Mathf::DegToRad;
		light.outerCone = 65 * Mathf::DegToRad;
		light.range = 1800.f;
		light.color = { 0.5f ,1 ,0 };
		renderer.GetRHI().CreateDepthStencil("SpotLight0", { 1024,1024 }, light.shadowMap);
	}

	{
		EntityHandle entity = myScene->CreateEntity();
		locPointLight = entity;
		Light& light = *entity->AddComponent<Light>().Get();
		light.type = LightType::Point;
		light.position = Vector3f{ 0,100,100 };
		light.intensity = 800000.f;
		light.range = 1200.f;
		light.color = { 0.65f ,.65f ,.96f };
		renderer.GetRHI().CreateDepthStencil("PointLight0", { 1024,1024 }, light.shadowMap, true);
	}


	std::shared_ptr<Material> unlit_material = std::make_shared<Material>();
	{
		MaterialDescription matDesc;
		matDesc.name = "Unlit Material";
		matDesc.domain = MaterialDomain::Surface;
		matDesc.shadingModel = ShadingModel::Unlit;
		matDesc.blendMode = BlendMode::Opaque;
		renderer.CreateMaterial(matDesc, *unlit_material);
	}

	std::shared_ptr<Material> material = std::make_shared<Material>();
	{
		MaterialDescription matDesc;
		matDesc.name = "Basic Material";
		matDesc.domain = MaterialDomain::Surface;
		matDesc.shadingModel = ShadingModel::Lit;
		matDesc.blendMode = BlendMode::Opaque;
		matDesc.materialShaderCode = "Textured.hlsli";
		renderer.CreateMaterial(matDesc, *material);
	}


	std::shared_ptr<Material> dragonMaterial = std::make_shared<Material>();
	{
		MaterialDescription matDesc;
		matDesc.name = "Dragon Material";
		matDesc.domain = MaterialDomain::Surface;
		matDesc.shadingModel = ShadingModel::Lit;
		matDesc.blendMode = BlendMode::Alpha;
		matDesc.materialShaderCode = "SolidColor.hlsli";
		renderer.CreateMaterial(matDesc, *dragonMaterial);
		dragonMaterial->SetTexture("NormalMap", defaultTextureN);
		dragonMaterial->SetTexture("MaterialMap", defaultTextureM);
	}

	std::shared_ptr<Material> glowMaterial = std::make_shared<Material>();
	{
		MaterialDescription matDesc;
		matDesc.name = "Glow Material";
		matDesc.domain = MaterialDomain::Surface;
		matDesc.shadingModel = ShadingModel::Unlit;
		matDesc.blendMode = BlendMode::Alpha;
		matDesc.materialShaderCode = "SolidColor.hlsli";
		renderer.CreateMaterial(matDesc, *glowMaterial);
	}

	if (!material->SetTexture("AlbedoTexture", chestTexture))
	{
		LOG("Failed to set AlbedoTexture");
	}
	if (!material->SetTexture("NormalMap", chestTextureN))
	{
		LOG("Failed to set normal texture");
	}
	if (!material->SetTexture("MaterialMap", chestTextureM))
	{
		LOG("Failed to set material texture");
	}
	PhysicsWorld& physicsWorld = *Engine::physicsWorld;

	//tga bro
	{
		std::shared_ptr<Animation> animationIdle = Engine::assetLibrary->GetAsset<Animation>("Data/Meshes/mario/run.fbx");

		std::shared_ptr<MaterialInstance> materialInstance = MaterialInstance::Create("Bro", material);
		materialInstance->SetTexture(0, texTgaBro);
		materialInstance->SetTexture(1, texTgaBroN);
		materialInstance->SetTexture(2, texTgaBroM);

		EntityHandle entity = myScene->CreateEntity();// *entity->AddEntity("TGA Bro");
		locTGAbro = entity;
		Geometry& geometry = *entity->AddComponent<Geometry>().Get();
		geometry.transform.myPosition.y -= 30.f;
		//myPlayerCamera.SetEntityPointer(locTGAbro.Get());

		Transform& transform = *entity->GetTransform();
		Rigidbody& rb = *entity->AddComponent<Rigidbody>().Get();

		transform.myPosition = { .5f,200,3 };

		BodyDescription desc;
		desc.userData = entity.Get();
		desc.isDynamic = true;
		desc.isKinematic = false;
		desc.position = transform.myPosition;
		rb.bodyHandle = physicsWorld.CreateBody(desc);
		ShapeDescription shapeDesc;
		shapeDesc.userData = desc.userData;
		auto shape = rb.bodyHandle.CreateCapsule(shapeDesc, 30, 80); //that is not actual height but center point distances..
		rb.shapes.push_back(shape);

		std::shared_ptr<Mesh> test = std::make_shared<Mesh>();
		ModelLoader::Get().LoadFromFile("Data/Meshes/mario/mesh.fbx", test);
		geometry.mesh = test;
		geometry.AddMaterial(0, materialInstance);
		geometry.AddMaterial(1, materialInstance);
		geometry.AddMaterial(2, materialInstance);
		geometry.AddMaterial(3, materialInstance);
		geometry.AddMaterial(4, materialInstance);
		geometry.AddMaterial(5, materialInstance);

		Animator& animator = *entity->AddComponent<Animator>().Get();
		animator.SetAnimation(animationIdle);

		entity->AddComponent<MarioController>();
		//myCamController.SetFocus(entity.Get());
		
	}

	

	{
		EntityHandle entity = myScene->CreateEntity();
		Geometry& geom = *entity->AddComponent<Geometry>().Get();
		geom.mesh = quadMesh;
		[[maybe_unused]] Transform& transform = *entity->GetTransform();
		//transform.myRotation = Quaternion::FromEulerYXZ(1, 1, 2);
		transform.myScale = { 10.f, 10.f, 10.f };
		std::shared_ptr<MaterialInstance> materialInstance = MaterialInstance::Create("Floor", material);
		materialInstance->SetTexture(0, floorTexture);
		materialInstance->SetTexture(1, floorTextureN);
		materialInstance->SetTexture(2, floorTextureM);
		geom.AddMaterial(0, materialInstance);
	}

	std::shared_ptr<MaterialInstance> boxMaterialInstance = MaterialInstance::Create("Box", material);
	locMaterial = boxMaterialInstance;
	locBallMesh = sphereMesh;

	{
		EntityHandle entity = myScene->CreateEntity();
		Geometry& geom = *entity->AddComponent<Geometry>().Get();
		geom.mesh = cubeMesh;
		Transform& transform = *entity->GetTransform();
		//transform.myRotation = Quaternion::FromEulerYXZ(0, 1, 0);
		transform.myScale = { 5.1f,5.1f,5.1f };
		transform.myPosition.y = 250.f;
		transform.myPosition.z = -500.f;
		boxMaterialInstance->SetTexture(0, floorTexture);
		boxMaterialInstance->SetTexture(1, floorTextureN);
		boxMaterialInstance->SetTexture(2, floorTextureM);
		geom.AddMaterial(0, boxMaterialInstance);

		Rigidbody& rb = *entity->AddComponent<Rigidbody>().Get();
		BodyDescription desc;
		desc.userData = entity.Get(); //this should be added automatically!
		desc.isDynamic = true;
		desc.isKinematic = false;
		desc.position = transform.myPosition;
		rb.bodyHandle = physicsWorld.CreateBody(desc);
		ShapeDescription shapeDesc;
		shapeDesc.userData = desc.userData;
		auto shape = rb.bodyHandle.CreateBox(shapeDesc, { 510,510,510 }); //this should be computed from something?
		
		b3Shape_SetFriction(HandleToId(shape), 0);
		rb.bodyHandle.SetAngularVelocity({ 0.f, 1.f, 0 });
		rb.shapes.push_back(shape);
	}
	

	//physical boxes
	{
		EntityHandle entity = myScene->CreateEntity();

		Transform& transform = *entity->GetTransform();
		Rigidbody& rb = *entity->AddComponent<Rigidbody>().Get();
		Geometry& geom = *entity->AddComponent<Geometry>().Get();
		geom.mesh = cubeMesh;
		boxMaterialInstance->SetTexture(0, floorTexture);
		boxMaterialInstance->SetTexture(1, floorTextureN);
		boxMaterialInstance->SetTexture(2, floorTextureM);
		geom.AddMaterial(0, boxMaterialInstance);

		transform.myPosition = { 156,50,3 };

		BodyDescription desc;
		desc.userData = entity.Get(); //this should be added automatically!
		desc.isDynamic = true;
		desc.isKinematic = false;
		desc.position = transform.myPosition;
		rb.bodyHandle = physicsWorld.CreateBody(desc);
		ShapeDescription shapeDesc;
		shapeDesc.userData = desc.userData;
		auto shape = rb.bodyHandle.CreateBox(shapeDesc, { 100,100,100 }); //this should be computed from something?
		rb.shapes.push_back(shape);
	}


	{
		EntityHandle entity = myScene->CreateEntity();

		Transform& transform = *entity->GetTransform();
		Rigidbody& rb = *entity->AddComponent<Rigidbody>().Get();
		Geometry& geom = *entity->AddComponent<Geometry>().Get();
		geom.mesh = cubeMesh;
		boxMaterialInstance->SetTexture(0, floorTexture);
		boxMaterialInstance->SetTexture(1, floorTextureN);
		boxMaterialInstance->SetTexture(2, floorTextureM);
		geom.AddMaterial(0, boxMaterialInstance);

		transform.myPosition = { 150,150,3 };
		transform.Rotate({ 0, 35 * Mathf::DegToRad,0 });

		BodyDescription desc;
		desc.userData = entity.Get();
		desc.isDynamic = true;
		desc.isKinematic = false;
		desc.position = transform.myPosition;
		desc.rotation = transform.myRotation;
		rb.bodyHandle = physicsWorld.CreateBody(desc);
		ShapeDescription shapeDesc;
		shapeDesc.userData = desc.userData;
		auto shape = rb.bodyHandle.CreateBox(shapeDesc, { 100,100,100 }); //this should be computed from something?
		rb.shapes.push_back(shape);
	}


	{
		EntityHandle entity = myScene->CreateEntity();

		Transform& transform = *entity->GetTransform();
		Rigidbody& rb = *entity->AddComponent<Rigidbody>().Get();
		Geometry& geom = *entity->AddComponent<Geometry>().Get();
		geom.mesh = sphereMesh;
		geom.transform.myScale = { 2.f, 2.f, 2.f };

		std::shared_ptr<MaterialInstance> materialInstance = MaterialInstance::Create("Ball", material);
		materialInstance->SetTexture(0, floorTexture);
		materialInstance->SetTexture(1, floorTextureN);
		materialInstance->SetTexture(2, floorTextureM);
		geom.AddMaterial(0, materialInstance);

		//geom.AddMaterial(0, boxMaterialInstance);

		transform.myPosition = { 356,300,3 };

		BodyDescription desc;
		desc.userData = entity.Get(); //this should be added automatically!
		desc.isDynamic = true;
		desc.isKinematic = false;
		desc.position = transform.myPosition;
		desc.angularDamping = 0.1f;
		rb.bodyHandle = physicsWorld.CreateBody(desc);
		ShapeDescription shapeDesc;
		shapeDesc.userData = desc.userData;
		//auto shape = rb.bodyHandle.CreateBox(shapeDesc, { 100,100,100 }); //this should be computed from something?
		auto shape = rb.bodyHandle.CreateSphere(shapeDesc, 200.f); //this should be computed from something?
		b3Shape_SetDensity(HandleToId(shape), 0.1f, true);
		rb.shapes.push_back(shape);
	}



	{

		EntityHandle entity = myScene->CreateEntity();

		Transform& transform = *entity->GetTransform();
		Rigidbody& rb = *entity->AddComponent<Rigidbody>().Get();

		//Geometry& geom = *entity->AddComponent<Geometry>(entity);
		transform.myPosition.y = -50.f;
		//Like
		//InitRigidbody(rb, isKinematic); -> needs entity, registry, physicsWorld
		BodyDescription desc;
		desc.userData = entity.Get(); //this should be added automatically!
		desc.isDynamic = false;
		desc.isKinematic = false;
		desc.position = transform.myPosition;
		
		//auto asdf = Matrix4x4<float>::CreateRotationAroundX(.25);
		//desc.rotation = asdf;
		
		rb.bodyHandle = physicsWorld.CreateBody(desc);
		ShapeDescription shapeDesc;
		shapeDesc.userData = desc.userData;
		auto shape = rb.bodyHandle.CreateBox(shapeDesc, { 10000,100,10000 });
		rb.shapes.push_back(shape);
		//take care on remove!
	}
	myFreeCam.SetPerspective(60.f * Mathf::DegToRad, 16.f / 9.f, 10, 50000.f);
	myCamController.Init(&myFreeCam);
}

void Game::OnInit()
{
	RegisterComponents();
	myShouldBeFreeCam = false;

	LoadLevelNamePaths(myLevels);
	Engine::debugConsole->BindMemberFunction("levels", &Game::ListPaths, this);
	Engine::debugConsole->BindMemberFunction("load", &Game::LoadLevel, this);

	MeshEffect::LoadMeshEffectes();
	ParticleSystem::LoadParticleSystemsData();

	myScene = std::make_unique<Scene>();
	myLoadingScene = std::make_unique<Scene>();
	std::shared_ptr<Texture> envMap = Engine::assetLibrary->GetAsset<Texture>("Data/Textures/T_Shipyard.dds");
	myScene->myEnironmentMap = envMap;
	myLoadingScene->myEnironmentMap = envMap;
	Renderer& renderer = *Engine::renderer;

	int scene = 30;
	if (!Config::GetArgsParser().GetOption<int>("-lv", scene))
	{
		LOG("ERROR {}", Config::GetArgsParser().GetError());

	}
	LOG("scene {}", scene);


	
	LoadTestScene();
	

	myFreeCam.SetPerspective(60.f * Mathf::DegToRad, 16.f / 9.f, 10, 50000.f);
	myCamController.Init(&myFreeCam);

	auto path = Engine::renderer->GetShaderRoot().generic_string();
	FileWatcher::Get().AddFile(path, [this](const std::string& s, FileEventType t) {
		s; t;
		Engine::renderer->CreatePipelines();

		myUglyDebugPlsRedo = true;
		});

	Engine::window->SetFileDropCallback([this](Vector2i p, std::vector<std::string> f) {
		std::stringstream ss;
		ss << "Files dropped at :" << p << "\n";
		for (size_t i = 0; i < f.size(); i++)
		{
			ss << " - " << f[i] << "\n";

			std::filesystem::path path = f[i];

			if (path.extension() == ".json")
			{
				ss << "RELOADING\n";
				myScene->ClearEntities();
				LevelImporter::LoadLevel(f[i], *myScene);
			}
		}
		LOG(ss.str());
		});
}
void Game::OnUpdate()
{
	if (!myScene->myLoadingMutex.try_lock())
	{
		myLoadingScene->BeginUpdate();
		myLoadingScene->Update();
		myLoadingScene->EndUpdate();
		return;
	}
	Renderer& renderer = *Engine::renderer;

	if (myUglyDebugPlsRedo)
	{
		Engine::assetLibrary->ReloadAssets<Material>();
		myUglyDebugPlsRedo = false;
	}

	if (myShouldBeFreeCam)
	{
		//myCamController.Update();
	}


	if (Input::IsKeyPressed(KeyCode::U))
	{
		renderer.SetStreched(!renderer.IsStreched());
	}
	if (Input::IsKeyPressed(KeyCode::Y))
	{
		Engine::window->SetNonExclusiveFullscreen(!Engine::window->IsNonExclusiveFullscreen());
	}

	if (Input::IsKeyPressed(KeyCode::K))
	{
		Engine::window->SetAcceptFileDrop(!Engine::window->GetAcceptFileDrop()); //IsAcceptingFileDrop?
	}

	if (Input::IsKeyPressed(KeyCode::F9))
	{
		static bool isVisible = true;
		isVisible = !isVisible;
		renderer.SetAllSpritesVisible(isVisible);
	}

	if (Input::IsKeyPressed(KeyCode::C))
	{
		myShouldBeFreeCam = !myShouldBeFreeCam;
	}

	//we dont have numpads :(
	[[maybe_unused]] bool numPad0 = false;//Input::IsKeyPressed(KeyCode::Numpad0) || Input::IsKeyPressed(KeyCode::Alpha0);
	[[maybe_unused]] bool numPad1 = false;//Input::IsKeyPressed(KeyCode::Numpad1) || Input::IsKeyPressed(KeyCode::Alpha1);
	[[maybe_unused]] bool numPad2 = false;//Input::IsKeyPressed(KeyCode::Numpad2) || Input::IsKeyPressed(KeyCode::Alpha2);
	[[maybe_unused]] bool numPad3 = false;//Input::IsKeyPressed(KeyCode::Numpad3) || Input::IsKeyPressed(KeyCode::Alpha3);
	[[maybe_unused]] bool numPad4 = false;//Input::IsKeyPressed(KeyCode::Numpad4) || Input::IsKeyPressed(KeyCode::Alpha4);
	[[maybe_unused]] bool numPad5 = false;//Input::IsKeyPressed(KeyCode::Numpad5) || Input::IsKeyPressed(KeyCode::Alpha5);
	[[maybe_unused]] bool numPad6 = false;//Input::IsKeyPressed(KeyCode::Numpad6) || Input::IsKeyPressed(KeyCode::Alpha6);
	[[maybe_unused]] bool numPad7 = false;//Input::IsKeyPressed(KeyCode::Numpad7) || Input::IsKeyPressed(KeyCode::Alpha7);
	[[maybe_unused]] bool numPad8 = false;//Input::IsKeyPressed(KeyCode::Numpad8) || Input::IsKeyPressed(KeyCode::Alpha8);
	[[maybe_unused]] bool numPad9 = false;//Input::IsKeyPressed(KeyCode::Numpad9) || Input::IsKeyPressed(KeyCode::Alpha9);


	if (numPad1)
	{
		std::shared_ptr<Animation> animationIdle = Engine::assetLibrary->GetAsset<Animation>("Animations/Idle/A_C_TGA_Bro_Idle_Brething.fbx");

		auto animator = locTGAbro->GetComponent<Animator>();
		animator->SetAnimation(animationIdle, 0.2f);
		animator->SetOverlayAnimation(nullptr, 0.2f);
	}

	if (numPad2)
	{
		std::shared_ptr<Animation> animationWalk = Engine::assetLibrary->GetAsset<Animation>("Animations/Locomotion/A_C_TGA_Bro_Walk.fbx");

		auto animator = locTGAbro->GetComponent<Animator>();
		animator->SetAnimation(animationWalk, 1.0f);
		animator->SetOverlayAnimation(nullptr, 1.0f);
	}

	if (numPad3)
	{
		std::shared_ptr<Animation> animationRun = Engine::assetLibrary->GetAsset<Animation>("Animations/Locomotion/A_C_TGA_Bro_Run.fbx");
		std::shared_ptr<Animation> animationWave = Engine::assetLibrary->GetAsset<Animation>("Animations/Idle/A_C_TGA_Bro_Idle_Wave.fbx");

		AnimationMask mask;
		mask.bones = {
			"RightShoulder",
			"RightArm",
			"RightForeArm",
			"RightHand",
			"RightHandThumb1",
			"RightHandThumb2",
			"RightHandThumb3",
			"RightHandThumb4",
			"RightHandIndex1",
			"RightHandIndex2",
			"RightHandIndex3",
			"RightHandIndex4",
			"RightHandMiddle1",
			"RightHandMiddle2",
			"RightHandMiddle3",
			"RightHandMiddle4",
			"RightHandRing1",
			"RightHandRing2",
			"RightHandRing3",
			"RightHandRing4",
			"RightHandPinky1",
			"RightHandPinky2",
			"RightHandPinky3",
			"RightHandPinky4",
		};

		auto animator = locTGAbro->GetComponent<Animator>();
		animator->SetAnimation(animationRun, 0.2f);
		animator->SetOverlayAnimation(animationWave, 0.2f);
		animator->SetAnimationMask(mask);
	}

	if (numPad4)
	{
		std::shared_ptr<Animation> animationIdle = Engine::assetLibrary->GetAsset<Animation>("Animations/Idle/A_C_TGA_Bro_Idle_Brething.fbx");
		auto animator = locTGAbro->GetComponent<Animator>();
		animator->SetAnimation(animationIdle);
		animator->SetOverlayAnimation(nullptr);
	}


	if (numPad7)
	{
		Light* light = locDirLight->GetComponent<Light>();
		if (light)
		{
			light->isActive = !light->isActive;
		}
	}
	if (numPad8)
	{
		Light* light = locPointLight->GetComponent<Light>();
		if (light)
		{
			light->isActive = !light->isActive;
		}
	}
	if (numPad9)
	{
		Light* light = locSpotLight->GetComponent<Light>();
		if (light)
		{
			light->isActive = !light->isActive;
		}
	}






	myScene->BeginUpdate();
	myScene->Update();
	myScene->EndUpdate();

	if (Input::IsKeyPressed(KeyCode::M))
	{
		if (!Engine::audioManager->IsPlaying(SFX::TEST_MUSIC))
		{
			Engine::audioManager->StopAllLoops();

			Engine::audioManager->PlayEventAtLocation(SFX::TEST_MUSIC, { 0, 90, 0 });
		}
		else
		{
			Engine::audioManager->StopLoop(SFX::TEST_MUSIC);
			Engine::audioManager->PlayLoop(SFX::MUSIC_Diorama);
			Engine::audioManager->PlayLoop(SFX::AMB_Diorama);
		}
	}

	{
		Vector3f lookDir;
		if (myShouldBeFreeCam)
		{
			lookDir = Vector3f(myCamController.GetLookDirection().x, 0, myCamController.GetLookDirection().z);
		}
		else
		{
			lookDir = Vector3f(myScene->GetCamera().GetView()[2][0], 0, myScene->GetCamera().GetView()[2][2]);
		}
		Matrix4f transform;// = Matrix4f::CreateLookAt(myCamController.GetPosition(), myCamController.GetPosition() + lookDir, { 0, 1, 0 });
		transform[2] = lookDir.GetNormalized().ToXYZ0();
		transform[1] = { 0.f, 1.f, 0.f, 0.f };
		transform[0] = (transform[2].ToXYZ().Cross(transform[1].ToXYZ())).ToXYZ0();
		transform[3] = myCamController.GetPosition().ToXYZ1();
		Engine::audioManager->SetListenerTransform(transform);
	}

	if (Input::IsKeyPressed(KeyCode::H))
	{
		Time::SetFixedDeltaTime(1.f / 60.f);
	}


	
	myScene->myLoadingMutex.unlock();

	//myFreeCam.SetPosition(myScene->GetAnyComponentByType<MarioController>()->GetEntity()->GetTransform()->GetPosition() + CommonUtilities::Vector3f(0, 100, -500));
	//myFreeCam.SetRotation(CommonUtilities::Quaternion::LookAt(myFreeCam.GetPosition(),
	//	myScene->GetAnyComponentByType<MarioController>()->GetEntity()->GetTransform()->GetPosition()).ToEuler());
}
void Game::OnFixedUpdate() {}
void Game::OnRender(GraphicsCommandList& inoutCommandList)
{
	const auto marioPos = myScene->GetAnyComponentByType<MarioController>()->GetEntity()->GetTransform()->GetPosition();
	const Vector3f camPos = marioPos + Vector3f(0, 100, -500);
	myFreeCam.SetPosition(camPos);
	myFreeCam.SetView(Matrix4f::CreateTranslation(camPos).GetFastInverse());

	if (myScene->myLoadingMutex.try_lock())
	{
		if (myShouldBeFreeCam)
		{
			Engine::renderer->Render(inoutCommandList, myFreeCam, *myScene);
		}
		else
		{
			Engine::renderer->Render(inoutCommandList, myScene->GetCamera(), *myScene);
		}
		myScene->myLoadingMutex.unlock();
	}
	else
	{
		Engine::renderer->Render(inoutCommandList, myLoadingScene->GetCamera(), *myLoadingScene);
	}
}
void Game::OnDestroy()
{
	//if (myScene)
	//{
	////	myScene->
	//}
}

void Game::RegisterComponents()
{
	Engine::componentRegistry->Register<Spinning>("Spinning_C");
	Engine::componentRegistry->Register<PlayerController>("PlayerController_C");
	Engine::componentRegistry->Register<EnemyStats>("EnemyStats_C");
	Engine::componentRegistry->Register<PlayerStats>("PlayerStats_C");
	Engine::componentRegistry->Register<EnemyManager>("EnemyManager_C");
	Engine::componentRegistry->Register<EnemyCrabController>("EnemyCrabController_C");
	Engine::componentRegistry->Register<EnemyMutateController>("EnemyMutateController_C");
	Engine::componentRegistry->Register<EnemyCultistController>("EnemyCultistController_C");
	Engine::componentRegistry->Register<NavMeshActor>("NavMeshActor_C");
	Engine::componentRegistry->Register<AnimationController>("AnimationController_C");
	Engine::componentRegistry->Register<PickUp>("Pickup_C");
	Engine::componentRegistry->Register<Trigger>("TriggerBoxEventHandler_C");

}

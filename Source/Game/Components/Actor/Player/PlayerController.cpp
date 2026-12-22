#include "PlayerController.h"
#include <Intersection.hpp>
#include <Input.h>
#include <Vector.hpp>
#include <Engine.h>
#include <Renderer/RHI/Objects/Camera.h>
#include <Renderer/Renderer.h>
#include "Navmesh/NavMesh.h"
#include <Scene/EngineComponents/SpringArmCameraController.h>
#include <Scene/Entity.h>
#include <Scene/EngineComponents/Geometry.h>
#include <Scene/EngineComponents/AnimationController.h>
#include "Components/Actor/NavmeshActor.h"
#include <WindowsWindow.h>
#include <Scene/EngineComponents/Rigidbody.h>
#include <Logger.h>
#include <Physics/PhysicsWorld.h>
#include <ResourceSystem/AssetLibrary.h>
#include <Scene/EngineComponents/MiscComponents.h>
#include <GameTime.h>
#include "PlayerStats.h" // TODO: Move playercontroller in to the Player folder
#include "../Enemy/EnemyStats.h"
#include "../Enemy/EnemiesController/BaseEnemyController.h"
#include <Components/PickUp.h>
#include <Misc/MeshEffect.h>
#include <REnderer/Particles/ParticleSystem.h>

#include <Scene/Animation/AnimationManager.h>
#include <Audio/AudioManager.h>
#include <Inventory/Item.h>

namespace CU = CommonUtilities;

PlayerController::~PlayerController()
{
	Engine::animationManager->GetEventManager().RemoveAllEventSubscriptions(this);
}

void PlayerController::Start()
{
	myMeleeAttackRadius = 250.f;
	myIsUsingInventory = false;
	myRespawnPosition = GetEntity()->GetTransform()->GetPosition();
	myNavmeshActorHandle = GetEntity()->GetComponentHandle<NavMeshActor>();
	if (myNavmeshActorHandle->IsActive())
	{
		myNavmeshActorHandle->AddController(&myPathFollowingController);
	}

	myStats = GetEntity()->GetComponentHandle<PlayerStats>();

	if (myStats.IsValid())
	{
		myPlayerInventory.SetPlayerStats(myStats.Get());
	}

	myDodgeTimer = myDodgeCoolDown;

	myRB = GetEntity()->AddComponent<Rigidbody>();
	BodyDescription desc;
	desc.userData = GetEntity(); //this should be added automatically!
	desc.isKinematic = true;
	desc.position = GetEntity()->GetTransform()->GetPosition();
	desc.rotation = GetEntity()->GetTransform()->GetRotation();
	auto body = Engine::physicsWorld->CreateBody(desc);

	myRB->bodyHandle = body;

	ShapeDescription shapeDesc;
	shapeDesc.density = 3.f;
	shapeDesc.userData = GetEntity();
	shapeDesc.enableSensorEvents = true;
	shapeDesc.filter.categoryBits = CollisionLayer::Player;
	shapeDesc.filter.maskBits = CollisionLayer::TriggerBox;
	auto shape = myRB->bodyHandle.CreateCapsule(shapeDesc, 75.f, 100.f); //add "hitbox"
	myRB->shapes.push_back(shape);

	GetEntity()->SubscribeBeginContactEvent(this);

	Engine::animationManager->GetEventManager().SetEventSubscription("PlayerFootstep", this,
		std::move([]([[maybe_unused]]const AnimationEventData& aData)
			{
				Engine::audioManager->PlayOneShot(SFX::Player_Footstep);
			}));

	Engine::animationManager->GetEventManager().SetEventSubscription("PlayerMelee_A_Throw", this,
		std::move([]([[maybe_unused]] const AnimationEventData& aData)
			{
				Engine::audioManager->PlayOneShot(SFX::Player_MeleeA_Throw);
			}));

	Engine::animationManager->GetEventManager().SetEventSubscription("PlayerMelee_B_Throw", this,
		std::move([]([[maybe_unused]] const AnimationEventData& aData)
			{
				Engine::audioManager->PlayOneShot(SFX::Player_MeleeB_Throw);
			}));


	Engine::animationManager->GetEventManager().SetEventSubscription("Slam_Bam_Wow", this,
		std::move([this]([[maybe_unused]] const AnimationEventData& aData)
			{
				nlohmann::json* data;
				if (MeshEffect::GetMeshEffectJsonData("fxf_slam_bam_wow_w", &data))
				{
					EntityHandle entity = GetEntity()->GetScene()->CreateEntity("Slam_Bam_Wow");
					auto floosh = entity->AddComponent<MeshEffect>();
					entity->GetTransform()->myPosition = GetEntity()->GetTransform()->GetPosition();
					floosh->Load(*data);
				}
				else
				{
					LOG("ERROR fxf_Slam_Bam_Wow_w");
				}
			}));


	myCheckPointEvent.Init([this]([[maybe_unused]] const CheckPointEvent& aEvent)
		{
			myRespawnPosition = aEvent.RespawnWorldPos;
		});
	myCheckPointEvent.Enable();

	myRespawnEvent.Init([this]([[maybe_unused]] const RespawnEvent& aEvent)
		{
			//TODO: replace with scene snapshot?
			GetEntity()->GetTransform()->myPosition = myRespawnPosition;
			GetEntity()->GetComponentHandle<AnimationController>()->ResetAnimationTree();
			GetEntity()->GetComponent<PlayerStats>()->Heal(10000);
			GetEntity()->GetComponent<PlayerStats>()->SetDeath(false);
			//aPlayer.GetEntity()->GetScene()->Reload();
		});
	myRespawnEvent.Enable();
}

void PlayerController::Update(const float aDeltaTime)
{
	UpdateInventory(aDeltaTime);

	if (ANY_DEBUG)
	{
		//test MeshEffect
		if (Input::IsKeyPressed(KeyCode::O))
		{
			nlohmann::json* data;
			if (MeshEffect::GetMeshEffectJsonData("fxf_floosh_w", &data))
			{
				EntityHandle entity = GetEntity()->GetScene()->CreateEntity("Floosh");
				auto floosh = entity->AddComponent<MeshEffect>();
				entity->GetTransform()->myPosition = GetEntity()->GetTransform()->GetPosition();
				floosh->Load(*data);
			}
			else
			{
				LOG("ERROR fxf_floosh_w");
			}
		}

		if (Input::IsKeyPressed(KeyCode::P))
		{
			nlohmann::json* data;
			if (ParticleSystem::GetParticleSystemJsonData("ps_particle_system_w", &data))
			{
				EntityHandle entity = GetEntity()->GetScene()->CreateEntity("ParticleSystem");
				auto ps = entity->AddComponent<ParticleSystem>();
				entity->GetTransform()->myPosition = GetEntity()->GetTransform()->GetPosition();
				ps->Load(*data);
			}
			else
			{
				LOG("ERROR ps_particle_system_w");
			}
		}
	}

	if (myCurrentAction == nullptr)
	{
		if (myActionList.empty())
		{
			//Add IDLE Action?
		}
		else
		{
			myCurrentAction = myActionList[0];
			myCurrentAction->OnStart(*this);
		}
	}
	else if (myCurrentAction->Update(*this, aDeltaTime))
	{
		if (myCurrentAction->IsCancelable())
		{
			myCurrentAction->Cancel(*this);
		}
		myCurrentAction = nullptr;
		delete myActionList[0];
		myActionList.erase(myActionList.begin());
	}

	if (Input::IsKeyPressed(KeyCode::MouseRight) && !myIsUsingInventory)
	{
		Camera* cam = &GetEntity()->GetScene()->GetCamera();
		CU::Vector2f mouseNDC = Engine::renderer->GetScreenToNDC(Input::GetMousePosition());
		myLatestRaycast.InitWithOriginAndDirection(cam->GetPosition(), cam->GetNDCToWorldDir(mouseNDC));

		AddAction(new RangedAttackAction(myLatestRaycast));
		AddAction(new WaitAction(.5f), true);

	}
	else if (Input::IsKeyPressed(KeyCode::Space) && !myIsUsingInventory)
	{
		if (myDodgeTimer >= myDodgeCoolDown)
		{
			AddAction(new DodgeAction());
			myDodgeTimer = 0.0f;
		}
	}
	else if (Input::GetKey(KeyCode::Shift) && !myIsUsingInventory)
	{
		if (Input::IsKeyPressed(KeyCode::MouseLeft))
		{
			AddAction(new MeleeAttackAction());
		}
	}
	else if (Input::IsKeyPressed(KeyCode::Alpha1) || Input::IsKeyPressed(KeyCode::Numpad1) || Input::IsKeyPressed(KeyCode::A))
	{
		AddAction(new RiptideAction);
	}
	else if (Input::IsKeyPressed(KeyCode::Alpha2) || Input::IsKeyPressed(KeyCode::Numpad2) || Input::IsKeyPressed(KeyCode::S))
	{
		AddAction(new SerratedGraspAction);
	}
	else if (Input::IsKeyPressed(KeyCode::Alpha3) || Input::IsKeyPressed(KeyCode::Numpad3) || Input::IsKeyPressed(KeyCode::D))
	{
		AddAction(new HideSkewerAction);
	}
	else if (Input::IsKeyPressed(KeyCode::Alpha4) || Input::IsKeyPressed(KeyCode::Numpad4) || Input::IsKeyPressed(KeyCode::F))
	{
		AddAction(new TridentStrikeAction);
	}
	else if (Input::GetKey(KeyCode::MouseLeft) && !myIsUsingInventory)
	{
		Camera* cam = &GetEntity()->GetScene()->GetCamera();
		CU::Vector2f mouseNDC = Engine::renderer->GetScreenToNDC(Input::GetMousePosition());
		myLatestRaycast.InitWithOriginAndDirection(cam->GetPosition(), cam->GetNDCToWorldDir(mouseNDC));

		EntityHandle enemyClickedOn = GetClickedEnemy();
		EntityHandle lootClickedOn = GetClickedLoot();
		if (enemyClickedOn.IsValid())
		{
			//float sqrDistToEnemy = (enemyClickedOn->GetTransform()->myPosition - GetEntity()->GetTransform()->myPosition).LengthSqr();
			AddAction(new WalkAction(enemyClickedOn));
			AddAction(new MeleeAttackAction(enemyClickedOn), true);
		}
		else if (lootClickedOn.IsValid())
		{
			//float sqrDistToEnemy = (lootClickedOn->GetTransform()->myPosition - GetEntity()->GetTransform()->myPosition).LengthSqr();
			AddAction(new WalkAction(lootClickedOn));
			AddAction(new PickUpPickUpAction(lootClickedOn), true);
		}
		//check if clicking on loot
			//add pickup
		else
		{
			AddAction(new WalkAction());
		}
	}

	if (myDodgeTimer < myDodgeCoolDown)
	{
		myDodgeTimer += aDeltaTime;
	}
	if (myRB)
		myRB->bodyHandle.SetPosition(GetEntity()->GetTransform()->myPosition);

#ifdef _DEBUG
	Engine::renderer->DrawSphere(GetEntity()->GetTransform()->myPosition, 10.f);
#endif
}

bool PlayerController::Load(const nlohmann::json& someData)
{
	myNavmesh = GetEntity()->GetScene()->GetNavMesh();
	//TODO: make it not remove islands if they are connected to oneways.... 
	//GETALLONEWAYS and add pos to vector remove all islands not connected to any... 
	const_cast<NavMesh*>(myNavmesh)->RemoveNotConnectedIslands(myNavmesh->GetNodeFromPosition(GetEntity()->GetTransform()->GetPosition()));

	LoadPlayerSpecficUI();

	if (GetEntity()->GetComponentHandle<Geometry>().IsValid()) //rotating and translating the player mesh correctly
	{
		//GetEntity()->GetComponent<Geometry>()->transform.Rotate({ 0, 0, -90.f * Mathf::DegToRad }); 
		GetEntity()->GetComponent<Geometry>()->transform.Rotate({ 0, 90.f * Mathf::DegToRad, 0 });
		GetEntity()->GetComponent<Geometry>()->transform.Translate({ 0, 80, 0 });
	}

	if (myNavmesh)
	{
		myLatestRaycast.InitWithOriginAndDirection(GetEntity()->GetTransform()->myPosition + CU::Vector3f{ 0.f, 99999.f, 0.f }, { 0, -1, 0 });

		CU::Vector3f position;
		if (myNavmesh->GetNodeFromRay(myLatestRaycast, position) != nullptr)
		{
			GetEntity()->GetTransform()->myPosition = position;
		}
	}

	// Temp items initialization
	{
		{
			std::shared_ptr<Item> item = Item::CreateItem(eItemType::Harpoon, myInventoryMaterial, "Better Harpoon", "Just Better, init?", "../Content/UI/Assets/T_UI_EnemyName_Crab_C.dds");
			item->AddModifier(eStatType::Attack, 50);
			myPlayerInventory.AddItem(item, 1);
		}
		{
			std::shared_ptr<Item> item = Item::CreateItem(eItemType::Harpoon, myInventoryMaterial, "Job Application", ":C", "../Content/UI/Assets/T_UI_Cursor_01_C.dds");
			item->AddModifier(eStatType::Attack, 100000);
			myPlayerInventory.AddItem(item, 1);
		}
		{
			std::shared_ptr<Item> testHealthPotion2 = Item::CreateItem(eItemType::Amulet, myInventoryMaterial, "Armor", "+20 Defence", "../Content/UI/Assets/T_UI_ActiveAbilities_C.dds");
			testHealthPotion2->AddModifier(eStatType::Defense, 20);
			myPlayerInventory.AddItem(testHealthPotion2, 1);
		}
		{
			std::shared_ptr<Item> testHealthPotion2 = Item::CreateItem(eItemType::Amulet, myInventoryMaterial, "HUD", "Its a HUD!", "../Content/UI/Assets/T_HUD_PlayerLevel_UI.dds");
			testHealthPotion2->AddModifier(eStatType::Defense, 20);
			myPlayerInventory.AddItem(testHealthPotion2, 1);
		}
		{
			std::shared_ptr<Item> testIronSword = Item::CreateItem(eItemType::Talisman, myInventoryMaterial, "Boss Healthbar", "Cheats Enabled", "../Content/UI/Assets/T_UI_Quest_01_C.dds");
			testIronSword->AddModifier(eStatType::Health, 1500);
			myPlayerInventory.AddItem(testIronSword, 1);
		}
		{
			std::shared_ptr<Item> testIronSword = Item::CreateItem(eItemType::Talisman, myInventoryMaterial, "Talisman", "Lookin' Sharp", "../Content/UI/Assets/T_UI_PlayerEssentials_C.dds");
			testIronSword->AddModifier(eStatType::Health, 60);
			myPlayerInventory.AddItem(testIronSword, 1);
		}
	}

	myDodgeCoolDown = someData.contains("DodgeCoolDown") ? someData["DodgeCoolDown"].get<float>() : 1.f;
	myDodgeSpeed = someData.contains("DodgeSpeed") ? someData["DodgeSpeed"].get<float>() : 500.f;
	return true;
}

void PlayerController::HandleDoubleClickEquip(int mainInventoryIndex)
{
	const auto& slots = myPlayerInventory.GetInventorySlots();
	const auto& activeEquipmentSlots = myPlayerInventory.GetActiveEquipmentInventorySlots();

	if (mainInventoryIndex < 0 || mainInventoryIndex >= static_cast<int>(slots.size()) || slots[mainInventoryIndex].IsEmpty())
	{
		return;
	}

	eItemType itemTypeToEquip = slots[mainInventoryIndex].item->itemType;

	int targetActiveSlotIndex = -1;
	for (size_t i = 0; i < activeEquipmentSlots.size(); ++i)
	{
		if (activeEquipmentSlots[i].CanBeEquippedToSlot(itemTypeToEquip))
		{
			targetActiveSlotIndex = static_cast<int>(i);
			break;
		}
	}

	if (targetActiveSlotIndex != -1)
	{
		myPlayerInventory.EquipItem(mainInventoryIndex, targetActiveSlotIndex);
	}
}

void PlayerController::LoadPlayerSpecficUI()
{
	Renderer& renderer = *Engine::renderer;
	CU::Vector2i screenSize = Engine::window->GetClientSize();
	//	float scale = (float)screenSize.y / 1080.f;

	CU::Vector2f screenResolution(screenSize.ToType<float>());

	// TODO: TEMPORARY

	std::shared_ptr<Material> material = std::make_shared<Material>();
	{
		MaterialDescription matDesc;
		matDesc.name = "UI Material";
		matDesc.domain = MaterialDomain::ScreenSurface;
		matDesc.shadingModel = ShadingModel::Unlit;
		matDesc.blendMode = BlendMode::Alpha;
		matDesc.materialShaderCode = "M_DefaultUI.hlsli";
		Engine::renderer->CreateMaterial(matDesc, *material);

		myUIMaterial = material;

		myHUDMaterial = MaterialInstance::Create("HUD Material", material);
		myHUDMaterial->SetTexture(0, Engine::assetLibrary->GetAsset<Texture>("../Content/UI/Assets/T_UI_PlayerEssentials_C.dds"));

		myInventoryMaterial = MaterialInstance::Create("Inventory Material", material);
		myInventoryMaterial->SetTexture(0, Engine::assetLibrary->GetAsset<Texture>("../Content/UI/Others/T_Inventory_UI.dds"));

		myInventoryBackgroundMaterial = MaterialInstance::Create("Tooltip Material", material);
		myInventoryBackgroundMaterial->SetTexture(0, Engine::assetLibrary->GetAsset<Texture>("../Content/UI/Others/TestInventory.dds"));
	}

	myInventoryBackgroundMaterial = MaterialInstance::Create("Tooltip Material", material);
	myInventoryBackgroundMaterial->SetTexture(0, Engine::assetLibrary->GetAsset<Texture>("../Content/UI/Others/TestInventory.dds"));

	myHarpoonSlotMaterial = MaterialInstance::Create("Harpoon Slot Material", material);
	myHarpoonSlotMaterial->SetTexture(0, Engine::assetLibrary->GetAsset<Texture>("../Content/UI/Loot/T_Loot_BetterHarpoon_UI.dds")); 

	myAmuletSlotMaterial = MaterialInstance::Create("Amulet Slot Material", material);
	myAmuletSlotMaterial->SetTexture(0, Engine::assetLibrary->GetAsset<Texture>("../Content/UI/Loot/T_Loot_BasicAmulet_UI.dds")); 

	myTalismanSlotMaterial = MaterialInstance::Create("Talisman Slot Material", material);
	myTalismanSlotMaterial->SetTexture(0, Engine::assetLibrary->GetAsset<Texture>("../Content/UI/Loot/T_Loot_BasicTalisman_UI.dds")); 

	std::shared_ptr<Material> ballMaterial = std::make_shared<Material>();
	{
		MaterialDescription matDesc;
		matDesc.name = "Ball Material";
		matDesc.domain = MaterialDomain::ScreenSurface;
		matDesc.shadingModel = ShadingModel::Unlit;
		matDesc.blendMode = BlendMode::Alpha;
		matDesc.materialShaderCode = "UI_Ball.hlsli";
		Engine::renderer->CreateMaterial(matDesc, *ballMaterial);

	}

	std::shared_ptr<MaterialInstance> healthMaterial = MaterialInstance::Create("Health Shader", ballMaterial);
	myHealthMaterial = healthMaterial;
	myHealthMaterial->SetTexture(0, Engine::assetLibrary->GetAsset<Texture>("../Content/UI/Others/T_SpherePacked_FX.dds"));
	myHealthMaterial->SetTexture(1, Engine::assetLibrary->GetAsset<Texture>("../Content/UI/Others/T_Swirl_FX.dds"));


	SpriteInstanceData playerEssentials;
	playerEssentials.Name = "Player Essentials";
	playerEssentials.Position = CU::Vector2f(0.0f, 0.70f) * screenResolution;
	playerEssentials.Scale = CU::Vector2f(1.25f, 1.25f);
	playerEssentials.isVisible = true;
	playerEssentials.Material = myHUDMaterial;
	playerEssentials.Zorder = 0.5f;
	playerEssentials.CalculateTextureSize();
	renderer.AddSpriteInstance(playerEssentials);

	SpriteInstanceData healthSprite;
	healthSprite.Name = "Health Sprite";
	healthSprite.Position = CU::Vector2f(0.022f, 0.79f) * screenResolution;
	healthSprite.Scale = CU::Vector2f(0.25f, 0.25f);
	healthSprite.isVisible = true;
	healthSprite.Material = myHealthMaterial;
	healthSprite.Zorder = 0.2f;
	healthSprite.CalculateTextureSize();
	renderer.AddSpriteInstance(healthSprite);
}

void PlayerController::UpdateInventory(const float aDeltaTime)
{

	myHealthMaterial->SetValue("MB_healthNormalized", myStats->GetCurrentHealth() / myStats->GetMaxHealth());

	// --- INVENTORY DRAG AND DROP & TOOLTIP LOGIC ---

#pragma region UI

	static bool isDragging = false;
	static bool isDraggingFromActive = false;
	static int removeIndex = -1;
	static int draggedIndex = -1;
	static std::shared_ptr<TextWidget> myTextWidget = nullptr;

	Renderer& renderer = *Engine::renderer;
	CU::Vector2f mousePos = Input::GetMousePosition();

	float startX, startY, slotSize, slotSpacing;
	int columns;
	GetInventoryLayout(startX, startY, slotSize, slotSpacing, columns);

	const auto& slots = myPlayerInventory.GetInventorySlots();
	auto& activeEquipmentSlots = myPlayerInventory.GetActiveEquipmentInventorySlots();

	//Dude i knwo its lazy but like it works lol
	activeEquipmentSlots[0].SetEquippableItemType(eItemType::Harpoon);
	activeEquipmentSlots[1].SetEquippableItemType(eItemType::Amulet);
	activeEquipmentSlots[2].SetEquippableItemType(eItemType::Talisman);


	CU::Vector2i screenSize = Engine::window->GetClientSize();
	float scale = static_cast<float>(screenSize.y) / 1080.f;

	// Synchronized with RefreshInventoryUI offsets
	float inventoryGridStartX = startX + 275.f;
	float inventoryGridStartY = startY + 689.f;

	float activeSlotStartX = startX + 523.5f;
	float activeSlotPosY = startY + (441.f * scale);

	auto ClearTooltip = [&renderer]() {
		renderer.RemoveSpriteInstance("Tooltip_Background");
		if (myTextWidget != nullptr)
		{
			renderer.SetTextWidget(nullptr);
			myTextWidget = nullptr;
		}
		};

	if (Input::IsKeyPressed(KeyCode::E))
	{
		myIsUsingInventory = !myIsUsingInventory;

		renderer.SetSpriteVisibility("Inventory Sprite", myIsUsingInventory);

		for (size_t i = 0; i < slots.size(); ++i)
		{
			renderer.SetSpriteVisibility("Slot_Background_" + std::to_string(i), myIsUsingInventory);
			renderer.SetSpriteVisibility("ItemIcon_" + std::to_string(i), myIsUsingInventory);
		}

		for (size_t i = 0; i < activeEquipmentSlots.size(); ++i)
		{
			renderer.SetSpriteVisibility("ActiveSlot_Background_" + std::to_string(i), myIsUsingInventory);
			renderer.SetSpriteVisibility("ActiveItemIcon_" + std::to_string(i), myIsUsingInventory);
		}

		if (myIsUsingInventory)
		{
			RefreshInventoryUI();
		}
		else
		{
			ClearTooltip();
		}
	}

	if (!myIsUsingInventory)
	{
		return;
	}

	// Check Main Inventory Slots
	for (int i = 0; i < static_cast<int>(slots.size()); ++i)
	{
		int col = i % columns;
		int row = i / columns;
		float slotX = inventoryGridStartX + (static_cast<float>(col) * slotSpacing);
		float slotY = inventoryGridStartY + (static_cast<float>(row) * slotSpacing);

		if (mousePos.x >= slotX && mousePos.x <= slotX + slotSize &&
			mousePos.y >= slotY && mousePos.y <= slotY + slotSize)
		{

			if (!slots[i].IsEmpty() && myIsUsingInventory)
			{
				std::string tooltipText = slots[i].item->itemName + "\n" + slots[i].item->description;

				CU::Vector2<float> tooltipPos = { slotX - (310.f * scale), slotY };
				int scaledFontSize = static_cast<int>(22.f * scale);

				renderer.RemoveSpriteInstance("Tooltip_Background");

				SpriteInstanceData tooltipBg;
				tooltipBg.Name = "Tooltip_Background";
				tooltipBg.Position = tooltipPos;
				tooltipBg.Size = { 300.f , 150.f };
				tooltipBg.Scale = { scale, scale };
				tooltipBg.isVisible = true;
				tooltipBg.Material = myInventoryBackgroundMaterial;
				tooltipBg.Zorder = 0.5f;
				tooltipBg.CalculateTextureSize();
				renderer.AddSpriteInstance(tooltipBg);

				CU::Vector2<float> textPos = {
					tooltipPos.x + (16.f * scale), tooltipPos.y + (24.f * scale)
				};

				myTextWidget = UILoader::LoadFont(
					"Test Font 1",
					tooltipText.c_str(),
					"../Content/UI/Fonts/berryrotunda.json",
					scaledFontSize,
					textPos
				);

				renderer.SetTextWidget(myTextWidget);
			}
			else
			{
				ClearTooltip();
			}
			break;
		}

		// Check Active Equipment Slots
		for (int i = 0; i < static_cast<int>(activeEquipmentSlots.size()); ++i)
		{
			float slotX = activeSlotStartX + (i * slotSpacing);
			float slotY = activeSlotPosY;

			if (mousePos.x >= slotX && mousePos.x <= slotX + slotSize &&
				mousePos.y >= slotY && mousePos.y <= slotY + slotSize)
			{
				if (!activeEquipmentSlots[i].IsEmpty() && myIsUsingInventory)
				{
					std::string tooltipText = activeEquipmentSlots[i].item->itemName + "\n" + activeEquipmentSlots[i].item->description;

					CU::Vector2<float> tooltipPos = { slotX - (310.f * scale), slotY };
					int scaledFontSize = static_cast<int>(22.f * scale);

					renderer.RemoveSpriteInstance("Tooltip_Background");

					SpriteInstanceData tooltipBg;
					tooltipBg.Name = "Tooltip_Background";
					tooltipBg.Position = tooltipPos;
					tooltipBg.Size = { 300.f , 150.f };
					tooltipBg.Scale = { scale, scale };
					tooltipBg.isVisible = true;
					tooltipBg.Material = myInventoryBackgroundMaterial;
					tooltipBg.Zorder = 0.5f;
					tooltipBg.CalculateTextureSize();
					renderer.AddSpriteInstance(tooltipBg);

					CU::Vector2<float> textPos = {
						tooltipPos.x + (16.f * scale),
						tooltipPos.y + (24.f * scale)
					};

					myTextWidget = UILoader::LoadFont(
						"Test Font 1",
						tooltipText.c_str(),
						"../Content/UI/Fonts/berryrotunda.json",
						scaledFontSize,
						textPos
					);

					renderer.SetTextWidget(myTextWidget);
				}
				else
				{
					ClearTooltip();
				}
				break;
			}
		}
	}

	if (myLeftClickHasBeenPressed)
	{
		myLastClickTime += aDeltaTime;

		if (myLastClickTime > 0.3f)
		{
			myLeftClickHasBeenPressed = false;
		}
	}

	if (Input::IsKeyPressed(KeyCode::MouseLeft))
	{
		static int lastClickedSlotIndex = -1;
		myLeftClickHasBeenPressed = true;
		bool clickedAnySlot = false;

		for (int i = 0; i < static_cast<int>(slots.size()); ++i)
		{
			int col = i % columns;
			int row = i / columns;
			float slotX = inventoryGridStartX + (static_cast<float>(col) * slotSpacing);
			float slotY = inventoryGridStartY + (static_cast<float>(row) * slotSpacing);

			if (mousePos.x >= slotX && mousePos.x <= slotX + slotSize &&
				mousePos.y >= slotY && mousePos.y <= slotY + slotSize)
			{
				clickedAnySlot = true;

				if (!slots[i].IsEmpty())
				{
					if (lastClickedSlotIndex == i && myLastClickTime < 0.3f)
					{
						HandleDoubleClickEquip(i);
						RefreshInventoryUI();
						ClearTooltip();

						lastClickedSlotIndex = -1;
						myLastClickTime = 1.0f;
						isDragging = false;
						myLeftClickHasBeenPressed = false;
						break;
					}
					else
					{
						lastClickedSlotIndex = i;
						myLastClickTime = 0.0f; 
						isDragging = true;
						draggedIndex = (int)i;
						isDraggingFromActive = false;
						break;
					}
				}
			}
		}

		if (!clickedAnySlot)
		{
			for (int i = 0; i < static_cast<int>(activeEquipmentSlots.size()); ++i)
			{
				float slotX = activeSlotStartX + (i * slotSpacing);
				float slotY = activeSlotPosY;

				if (mousePos.x >= slotX && mousePos.x <= slotX + slotSize &&
					mousePos.y >= slotY && mousePos.y <= slotY + slotSize)
				{
					if (!activeEquipmentSlots[i].IsEmpty())
					{
						isDragging = true;
						draggedIndex = (int)i;
						isDraggingFromActive = true;
						break;
					}
				}
			}
		}
	}

	if (isDragging && Input::IsKeyReleased(KeyCode::MouseLeft))
	{
		int targetIndex = -1;
		int targetActiveIndex = -1;

		for (int i = 0; i < slots.size(); ++i)
		{
			int col = i % columns;
			int row = i / columns;
			float slotX = inventoryGridStartX + (static_cast<float>(col) * slotSpacing);
			float slotY = inventoryGridStartY + (static_cast<float>(row) * slotSpacing);

			if (mousePos.x >= slotX && mousePos.x <= slotX + slotSize &&
				mousePos.y >= slotY && mousePos.y <= slotY + slotSize)
			{
				targetIndex = (int)i;
				break;
			}
		}

		for (int i = 0; i < activeEquipmentSlots.size(); ++i)
		{
			float slotX = activeSlotStartX + (i * slotSpacing);
			float slotY = activeSlotPosY;

			if (mousePos.x >= slotX && mousePos.x <= slotX + slotSize &&
				mousePos.y >= slotY && mousePos.y <= slotY + slotSize)
			{
				targetActiveIndex = (int)i;
				break;
			}
		}

		if (!isDraggingFromActive && targetIndex != -1)
		{
			myPlayerInventory.MoveItem(draggedIndex, targetIndex);
			RefreshInventoryUI();
			ClearTooltip();
		}
		else if (!isDraggingFromActive && targetActiveIndex != -1)
		{
			myPlayerInventory.EquipItem(draggedIndex, targetActiveIndex);
			RefreshInventoryUI();
			ClearTooltip();
		}
		else if (isDraggingFromActive && targetIndex != -1)
		{
			myPlayerInventory.UnequipItem(draggedIndex, targetIndex);
			RefreshInventoryUI();
			ClearTooltip();
		}

		isDragging = false;
		draggedIndex = -1;
	}

	if (Input::IsKeyPressed(KeyCode::MouseRight))
	{
		for (int i = 0; i < static_cast<int>(slots.size()); ++i)
		{
			int col = i % columns;
			int row = i / columns;
			float slotX = inventoryGridStartX + (static_cast<float>(col) * slotSpacing);
			float slotY = inventoryGridStartY + (static_cast<float>(row) * slotSpacing);

			if (mousePos.x >= slotX && mousePos.x <= slotX + slotSize &&
				mousePos.y >= slotY && mousePos.y <= slotY + slotSize)
			{
				if (!slots[i].IsEmpty())
				{
					DropItem(i);
					ClearTooltip();
					break;
				}
			}
		}
	}

	if (myIsUsingInventory)
	{
		static CU::Vector2i lastScreenSize = { 0, 0 };
		CU::Vector2i currentScreenSize = Engine::window->GetClientSize();
		if (currentScreenSize.x > 0 && currentScreenSize.y > 0 &&
			(currentScreenSize.x != lastScreenSize.x || currentScreenSize.y != lastScreenSize.y))
		{
			RefreshInventoryUI();
			lastScreenSize = currentScreenSize;
		}
	}
}

void PlayerController::GetInventoryLayout(float& outStartX, float& outStartY, float& outSlotSize, float& outSlotSpacing, int& outColumns)
{
	outSlotSize = 70.f;
	outSlotSpacing = 82.48f;
	outColumns = 6;

	outStartX = 1080.f;
	outStartY = 30.f;
}

void PlayerController::RefreshInventoryUI()
{
	Renderer& renderer = *Engine::renderer;
	const auto& slots = myPlayerInventory.GetInventorySlots();
	const auto& activeEquipmentSlots = myPlayerInventory.GetActiveEquipmentInventorySlots();

	float startX, startY, slotSize, slotSpacing;
	int columns;
	GetInventoryLayout(startX, startY, slotSize, slotSpacing, columns);

	CU::Vector2i screenSize = Engine::window->GetClientSize();
	float scale = static_cast<float>(screenSize.y) / 1080.f;

	renderer.RemoveSpriteInstance("Inventory Sprite");

	SpriteInstanceData inventorySprite;
	inventorySprite.Name = "Inventory Sprite";
	inventorySprite.Position = CommonUtilities::Vector2<float>(startX, startY);
	inventorySprite.Scale = CommonUtilities::Vector2<float>(scale, scale);
	inventorySprite.isVisible = true;
	inventorySprite.Material = myInventoryMaterial;
	inventorySprite.Zorder = 0.5f;
	inventorySprite.CalculateTextureSize();
	renderer.AddSpriteInstance(inventorySprite);

	for (int i = 0; i < static_cast<int>(slots.size()); ++i)
	{
		int col = i % columns;
		int row = i / columns;
		CU::Vector2<float> slotPos = { (startX + 275.f) + (col * slotSpacing), (startY + 689.f) + (row * slotSpacing) };

		std::string bgName = "Slot_Background_" + std::to_string(i);
		std::string iconName = "ItemIcon_" + std::to_string(i);

		renderer.RemoveSpriteInstance(bgName);
		renderer.RemoveSpriteInstance(iconName);

		//SpriteInstanceData slotBg;
		//slotBg.Name = bgName;
		//slotBg.Position = slotPos;
		//slotBg.Size = { slotSize, slotSize };
		//slotBg.isVisible = true;
		//slotBg.Material = myInventoryBackgroundMaterial;
		//slotBg.Zorder = 0.5f;
		//slotBg.CalculateTextureSize();
		//renderer.AddSpriteInstance(slotBg);

		if (!slots[i].IsEmpty())
		{
			SpriteInstanceData itemIcon;
			itemIcon.Name = iconName;
			itemIcon.Position = slotPos;
			itemIcon.Size = { slotSize, slotSize };
			itemIcon.isVisible = true;
			itemIcon.Material = slots[i].item->materialInstance;
			itemIcon.Zorder = 0.5f;
			itemIcon.CalculateTextureSize();
			renderer.AddSpriteInstance(itemIcon);
		}
	}

	float activeSlotStartX = startX + 523.5f;
	float activeSlotStartY = startY + (441.f * scale);
	float activeSlotSpacing = slotSpacing;

	for (int i = 0; i < static_cast<int>(activeEquipmentSlots.size()); ++i)
	{
		CU::Vector2<float> activeSlotPos = { activeSlotStartX + (i * activeSlotSpacing), activeSlotStartY };

		std::string bgName = "ActiveSlot_Background_" + std::to_string(i);
		std::string iconName = "ActiveItemIcon_" + std::to_string(i);

		renderer.RemoveSpriteInstance(bgName);
		renderer.RemoveSpriteInstance(iconName);

		std::shared_ptr<MaterialInterface> selectedSlotMaterial = myInventoryBackgroundMaterial;
		if (i == 0)     
		{
			selectedSlotMaterial = myHarpoonSlotMaterial;
		}
		else if (i == 1) 
		{
			selectedSlotMaterial = myAmuletSlotMaterial;
		}
		else if (i == 2) 
		{
			selectedSlotMaterial = myTalismanSlotMaterial;
		}

		if (!activeEquipmentSlots[i].IsEmpty())
		{
			SpriteInstanceData activeItemIcon;
			activeItemIcon.Name = iconName;
			activeItemIcon.Position = activeSlotPos;
			activeItemIcon.Size = { slotSize, slotSize };
			activeItemIcon.isVisible = true;
			activeItemIcon.Material = activeEquipmentSlots[i].item->materialInstance;
			activeItemIcon.Zorder = 0.5f;
			activeItemIcon.CalculateTextureSize();
			renderer.AddSpriteInstance(activeItemIcon);
		}
		else
		{

			SpriteInstanceData activeSlotBg;
			activeSlotBg.Name = bgName;
			activeSlotBg.Position = activeSlotPos;
			activeSlotBg.Size = { slotSize, slotSize };
			activeSlotBg.isVisible = true;
			activeSlotBg.Material = selectedSlotMaterial;
			activeSlotBg.Zorder = 0.5f;
			activeSlotBg.CalculateTextureSize();
			renderer.AddSpriteInstance(activeSlotBg);
		}
	}
}

void PlayerController::AddAction(Action* anAction, bool anAddativeStatus)
{
	if (anAddativeStatus)
	{
		myActionList.push_back(anAction);
		return;
	}

	if (myCurrentAction && myCurrentAction->IsCancelable())
	{
		myCurrentAction->Cancel(*this);
		for (size_t i = 0; i < myActionList.size(); ++i)
			delete myActionList[i];
		myActionList.clear();
		myCurrentAction = anAction;
		myCurrentAction->OnStart(*this);
	}
	else
	{
		int firstCancelableIndex = 0;
		for (size_t i = 1; i < myActionList.size(); ++i)
		{
			if (firstCancelableIndex > 0)
			{
				delete myActionList[i];
			}
			else if (myActionList[i]->IsCancelable())
			{
				firstCancelableIndex = static_cast<int>(i);
				delete myActionList[i];
			}
		}
		if (firstCancelableIndex > 0)
			myActionList.erase(myActionList.begin() + firstCancelableIndex, myActionList.end());
	}
	myActionList.push_back(anAction);
}

const ComponentHandle<PlayerStats> PlayerController::GetStats() const
{
	return myStats;
}

void PlayerController::DropItem(int inventoryIndex)
{
	const auto& slots = myPlayerInventory.GetInventorySlots();

	if (inventoryIndex < 0 || inventoryIndex >= slots.size() || slots[inventoryIndex].IsEmpty())
	{
		return;
	}

	std::shared_ptr<Item> droppedItem = slots[inventoryIndex].item;

	myPlayerInventory.RemoveItem(inventoryIndex);
	RefreshInventoryUI();

	CommonUtilities::Vector3f spawnPosition = GetEntity()->GetTransform()->GetPosition();
	auto dropEntity = GetEntity()->GetScene()->CreateEntity(droppedItem->itemName.c_str());
	dropEntity->GetTransform()->myPosition = spawnPosition;

	auto pickUpComp = dropEntity->AddComponent<PickUp>();
	pickUpComp->SetItem(droppedItem);

	auto geometryComp = dropEntity->AddComponent<Geometry>();
	if (geometryComp)
	{
		geometryComp->mesh = Engine::assetLibrary->GetAsset<Mesh>("../Content/Meshes/DefaultPickupMesh.fbx");
		geometryComp->AddMaterial(0, Engine::assetLibrary->GetAsset<Material>(""));
	}

	LOG("Dropped {} into the world.", droppedItem->itemName);
}

EntityHandle PlayerController::GetClickedEnemy()
{
	RaycastHit hit;
	if (Engine::physicsWorld->Raycast(myLatestRaycast.GetOrigin(), myLatestRaycast.GetDirection() * 10000.f, hit, CollisionLayer::Enemy))
	{
		return static_cast<Entity*>(hit.userData)->GetHandle();
	}

	return EntityHandle();
}

EntityHandle PlayerController::GetClickedLoot()
{
	RaycastHit hit;
	if (Engine::physicsWorld->Raycast(myLatestRaycast.GetOrigin(), myLatestRaycast.GetDirection() * 10000.f, hit, CollisionLayer::Loot))
	{
		return static_cast<Entity*>(hit.userData)->GetHandle();
	}

	return EntityHandle();
}


//WALK

bool WalkAction::Update(PlayerController& aPlayer, float aDeltaTime)
{
	UNREFERENCED_PARAMETER(aDeltaTime);
	bool ret = false;

	if (myTarget.IsValid())
	{
		float sqrDistToEnemy = (myTarget->GetTransform()->myPosition - aPlayer.GetEntity()->GetTransform()->myPosition).LengthSqr();
		ret = sqrDistToEnemy < aPlayer.myMeleeAttackRadius * aPlayer.myMeleeAttackRadius;

	}
	else 
	ret = aPlayer.myNavmeshActorHandle->myPathData.ReachedEnd;


	if (ret)
	{
		aPlayer.myNavmeshActorHandle->StopMovement();
	}
	return ret;
}

void WalkAction::OnStart(PlayerController& aPlayer)
{
	aPlayer.myNavmeshActorHandle->myPathData.ReachedEnd = true;
	//aPlayer.myNavmeshActorHandle->StopMovement();

	PathFollowingInData myData = { aPlayer.GetEntity()->GetTransform()->myPosition, &aPlayer.myNavmeshActorHandle->myLastNode };
	if (myTarget)
	{
		PathFollowingInData targetData = { myTarget->GetTransform()->GetPosition(), nullptr};
		aPlayer.myNavmesh->CreatePath(aPlayer.myNavmeshActorHandle->myPathData, myData, targetData);
	}
	else
	{
		aPlayer.myNavmesh->CreatePath(aPlayer.myNavmeshActorHandle->myPathData, myData, aPlayer.GetLatestRayCast());
	}


	if (aPlayer.myNavmeshActorHandle->myPathData.Path.size() > 1)
	{
		const float minimumPathLength = 30.f;
		bool pathIsTooShort = (aPlayer.myNavmeshActorHandle->myPathData.Path.back() - aPlayer.GetEntity()->GetTransform()->myPosition).LengthSqr() < minimumPathLength * minimumPathLength;

		if (!pathIsTooShort)
		{
			aPlayer.GetEntity()->GetComponentHandle<AnimationController>()->GetTree()->SetBool("IsRunning", true);
			CU::Vector3f startToEndDir = (aPlayer.myNavmeshActorHandle->myPathData.Path[1] - aPlayer.myNavmeshActorHandle->myPathData.Path.front()).GetNormalized();
			aPlayer.myNavmeshActorHandle->SetVelocity(startToEndDir * aPlayer.myNavmeshActorHandle->GetMaxSpeed());
			return;
		}
	}


	CU::Rayf straightDown;
	straightDown.InitWithOriginAndDirection(aPlayer.GetEntity()->GetTransform()->myPosition + CU::Vector3f{ 0.f, 9999.f, 0.f }, { 0, -1, 0 });

	CU::Vector3f position;
	if (aPlayer.myNavmesh->GetNodeFromRay(straightDown, position, &aPlayer.myNavmeshActorHandle->myLastNode) != nullptr)
	{
		aPlayer.GetEntity()->GetTransform()->myPosition = position;
	}
}

bool WalkAction::Cancel(PlayerController& aPlayer)
{
	aPlayer.GetEntity()->GetComponentHandle<AnimationController>()->GetTree()->SetBool("IsRunning", false);
	aPlayer.myNavmeshActorHandle->myPathData.ReachedEnd = true;
	aPlayer.myNavmeshActorHandle->CancelPath();
	return true;
}

//RANGED

bool RangedAttackAction::Update(PlayerController& aPlayer, float aDeltaTime)
{
	myCountdown -= aDeltaTime;
	if (myCountdown > 0)
		return false;

	const float projectilespeed = 1800.f;


	{ // spawn spear
		EntityHandle entity = aPlayer.GetEntity()->GetScene()->CreateEntity("Ball");

		Transform& transform = *entity->GetTransform();
		Rigidbody& rb = *entity->AddComponent<Rigidbody>().Get();

		transform.myPosition = aPlayer.GetEntity()->GetTransform()->GetPosition();
		transform.myScale = { 1.f,1.f,1.f };
		//transform.myRotation = CU::Quaternion::LookAt(transform.myPosition, myTarget);

		BodyDescription desc;
		desc.userData = entity.Get(); //this should be added automatically!
		desc.isDynamic = true;
		desc.isKinematic = false;
		desc.isBullet = true;
		desc.position = transform.myPosition;
		desc.position.y += 150.f;
		desc.angularDamping = 1.f;
		
		desc.gravityScale = 0.f;
		myTarget.y += 50.f;
		CommonUtilities::Vector3f direction = CU::Quaternion::LookAt(desc.position, myTarget).ToMatrix4x4().GetRow(2).ToXYZ();

		//direction.y = 0;
		//direction.Normalize();
		desc.linearVelocity = direction * projectilespeed;
		auto body = Engine::physicsWorld->CreateBody(desc);
		rb.bodyHandle = body;
		ShapeDescription shapeDesc;
		shapeDesc.density = 3.f;
		shapeDesc.userData = entity.Get();
		shapeDesc.enableContactEvents = true;
		shapeDesc.filter.categoryBits = CollisionLayer::PlayerProjectile;
		shapeDesc.filter.maskBits = CollisionLayer::All;

		auto shape = body.CreateSphere(shapeDesc, 10);
		rb.shapes.push_back(shape);

		Geometry& geom = *entity->AddComponent<Geometry>().Get();
		geom.mesh = Engine::assetLibrary->GetAsset<Mesh>("Character/PlayerBlockout/SM_Player_Harpoon.fbx");
		geom.transform.myRotation = CU::Quaternion::LookAt(transform.myPosition, myTarget);
		//geom.transform.Rotate({ 0,0,180 * Mathf::DegToRad });

		geom.AddMaterial(0, Engine::assetLibrary->GetDefaultAsset<Material>());
		geom.materials = aPlayer.GetEntity()->GetComponent<Geometry>()->materials;
		ComponentHandle<BaseStats> bs = entity->AddComponent<BaseStats>();
		bs->SetDamage(aPlayer.GetEntity()->GetComponent<PlayerStats>()->GetDamage());

		entity->AddComponent<TimeToLive>();
	}
	return true;
}

void RangedAttackAction::OnStart(PlayerController& aPlayer)
{
	aPlayer.GetEntity()->GetComponentHandle<AnimationController>()->GetTree()->SetTrigger("DoRangedAttack");
	myCountdown = .2f;

	//Rotate
	CU::Plane<float> plane;
	plane.InitWithPointAndNormal(aPlayer.GetEntity()->GetTransform()->GetPosition(), CommonUtilities::Vector3f::up);

	CU::Vector3f intersectionPoint;
	CU::IntersectionPlaneRay(plane, myRay, intersectionPoint);

	CommonUtilities::Quaternion targetRot = CommonUtilities::Quaternion::LookAt(aPlayer.GetEntity()->GetTransform()->GetPosition(), intersectionPoint);
	aPlayer.GetEntity()->GetTransform()->myRotation = targetRot;
	myTarget = intersectionPoint;
	myIsCancelable = false;
}

bool RangedAttackAction::Cancel(PlayerController& aPlayer)
{
	UNREFERENCED_PARAMETER(aPlayer);
	return false;
}

//WAIT

bool WaitAction::Update(PlayerController& aPlayer, float aDeltaTime)
{
	UNREFERENCED_PARAMETER(aPlayer);
	myTimer -= aDeltaTime;
	if (myTimer > 0)
		return false;
	return true;
}

//MELEE

bool MeleeAttackAction::Update(PlayerController& aPlayer, float aDeltaTime)
{
	myTimer -= aDeltaTime;
	return myTimer < 0;
}

void MeleeAttackAction::OnStart(PlayerController& aPlayer)
{
	AnimationTree* playerAnimTree = aPlayer.GetEntity()->GetComponentHandle<AnimationController>()->GetTree().get();

	if (myTarget.IsValid())
	{
		ComponentHandle<EnemyStats> enemyStats = myTarget->GetComponentHandle<EnemyStats>();
		enemyStats->TakeDamage(aPlayer.GetStats()->GetDamage());
	}

	std::string animName;

	static int second = 0;
	//TODO fix
	if (second++ % 2 == 0)
	{
		playerAnimTree->SetTrigger("DoBasicMeleeAttack_A");
		myAttackIndex = 0;
		animName = "LMBState_A";
	}
	else
	{
		playerAnimTree->SetTrigger("DoBasicMeleeAttack_B");
		myAttackIndex = 1;
		animName = "LMBState_B";
	}

	myTimer = playerAnimTree->GetAnimationState(animName).GetDuration();

	if (myTarget.IsValid())
	{
		CU::Vector3f dirToEnemy = myTarget.Get()->GetTransform()->myPosition - aPlayer.GetEntity()->GetTransform()->myPosition;
		dirToEnemy.y = 0.f;
		dirToEnemy.Normalize();

		aPlayer.GetEntity()->GetTransform()->myRotation = CU::Quaternion::FromDirection(dirToEnemy);
	}
	myIsCancelable = false;
}

bool MeleeAttackAction::Cancel([[maybe_unused]] PlayerController& aPlayer)
{
	return true;
}

//DODGE

bool DodgeAction::Update(PlayerController& aPlayer, float aDeltaTime)
{
	myEnterDodgeTime -= aDeltaTime;

	CU::Vector3f newPosition = aPlayer.GetEntity()->GetTransform()->myPosition + (myDirection * aPlayer.myDodgeSpeed * aDeltaTime); //TODO: Make dodge speed tweakable

	CU::Rayf straightDown;
	straightDown.InitWithOriginAndDirection(newPosition + CU::Vector3f{ 0.f, 9999.f, 0.f }, { 0, -1, 0 });
	if (aPlayer.myNavmesh->GetNodeFromRay(straightDown, newPosition) != nullptr)
	{
		CU::Vector3f deltaPosition = newPosition - aPlayer.GetEntity()->GetTransform()->myPosition;
		aPlayer.GetEntity()->GetTransform()->myPosition = newPosition;
	}
	else
	{
		return true;
	}

	AnimationTree* playerAnimTree = aPlayer.GetEntity()->GetComponentHandle<AnimationController>()->GetTree().get();
	const std::string& currAnimName = playerAnimTree->GetCurrentAnimationState().GetName();

	bool blendIsDone = myEnterDodgeTime < 0.0f;

	return blendIsDone && currAnimName != "DodgeState";
}

void DodgeAction::OnStart(PlayerController& aPlayer)
{
	myEnterDodgeTime = 0.3f; //should be just larger than the transition to dodge blend time

	Camera* cam = &aPlayer.GetEntity()->GetScene()->GetCamera();
	CU::Vector2f mouseNDC = Engine::renderer->GetScreenToNDC(Input::GetMousePosition());
	CU::Rayf mouseRay = { cam->GetPosition(), cam->GetNDCToWorldDir(mouseNDC) };

	CU::Plane<float> plane = { aPlayer.GetEntity()->GetTransform()->myPosition, { 0, 1, 0 } };
	CU::Vector3f intersectionPoint;
	if (CU::IntersectionPlaneRay(plane, mouseRay, intersectionPoint))
	{
		myDirection = intersectionPoint - aPlayer.GetEntity()->GetTransform()->myPosition;
		myDirection.y = 0.0f;
		myDirection.Normalize();

		aPlayer.GetEntity()->GetTransform()->myRotation = CU::Quaternion::FromDirection(myDirection);

		aPlayer.myNavmeshActorHandle->myPathData.ReachedEnd = true;
		aPlayer.myNavmeshActorHandle->myPathData.Path.clear();
		aPlayer.myNavmeshActorHandle->StopMovement();

		aPlayer.GetEntity()->GetComponentHandle<AnimationController>()->GetTree()->SetTrigger("DoDodge");
	}
}

bool DodgeAction::Cancel(PlayerController& aPlayer)
{
	return true;
}

//bool HurtAction::Update(PlayerController& aPlayer, float aDeltaTime)
//{
//	//aPlayer.GetEntity()->GetComponentHandle<AnimationController>()->GetTree()->SetTrigger("DoHurt", false);
//	return true;
//}
//
//void HurtAction::OnStart(PlayerController& aPlayer)
//{
//	//aPlayer.GetEntity()->GetComponentHandle<AnimationController>()->GetTree()->SetTrigger("DoHurt");
//
//}

//DEATH
void DeathAction::OnStart(PlayerController& aPlayer)
{
	aPlayer.GetEntity()->GetComponentHandle<AnimationController>()->GetTree()->SetTrigger("DoDeath");
	myTimer = 2.f;
}

bool DeathAction::Update(PlayerController& aPlayer, float aDeltaTime)
{
	myTimer -= aDeltaTime;
	if (myTimer < 0)
	{
		RespawnEvent re;
		EventBus<RespawnEvent>::Raise(re);
		return true;
	}
	return false;
}


bool PlayerController::GetIsUsingInventory()
{
	return myIsUsingInventory;
}

void PickUpPickUpAction::OnStart(PlayerController& aPlayer)
{
	if (myTarget)
	{
		PickUp* pickUp = myTarget->GetComponent<PickUp>();
		if (pickUp)
		{
			std::shared_ptr<Item> itemToAdd = pickUp->GetItem();
			if (itemToAdd)
			{
				if (aPlayer.GetInventory().AddItem(itemToAdd, 1))
				{
					LOG("Picking up {} ", myTarget->GetName());

					if (aPlayer.GetIsUsingInventory())
					{
						aPlayer.RefreshInventoryUI();
					}

					myTarget->Destroy();
				}
				else
				{
					LOG("Inventory is full!");
				}
			}
			else
			{
				LOG("Warning: PickUp entity has no Item data assigned!");
			}
		}
	}
}


void ForceMovePlayer::OnStart(PlayerController& aPlayer)
{
	auto& animationTree = aPlayer.GetEntity()->GetComponentHandle<AnimationController>()->GetTree();
	animationTree->PlayState(myAnimationName);
	myDuration = animationTree->GetStateDuration(myAnimationName.c_str());
	myTimer = 0;
}

bool ForceMovePlayer::Update(PlayerController& aPlayer, float aDeltaTime)
{

	auto& animationTree = aPlayer.GetEntity()->GetComponentHandle<AnimationController>()->GetTree();
	aPlayer.GetEntity()->GetTransform()->myPosition = Mathf::Lerp(aPlayer.GetEntity()->GetTransform()->myPosition, myTargetPosisiton, myTimer / myDuration);
	myTimer += aDeltaTime;

	return myTimer >= myDuration;
}

RiptideAction::~RiptideAction()
{
}

void RiptideAction::OnStart(PlayerController& aPlayer)
{
	auto& animTree = aPlayer.GetEntity()->GetComponentHandle<AnimationController>()->GetTree();
	animTree->SetTrigger("DoRiptide");
	myTimer = animTree->GetAnimationState("RiptideState").GetDuration();
	myIsCancelable = false;


	Camera* cam = &aPlayer.GetEntity()->GetScene()->GetCamera();
	CU::Vector2f mouseNDC = Engine::renderer->GetScreenToNDC(Input::GetMousePosition());
	CU::Rayf mouseRay = { cam->GetPosition(), cam->GetNDCToWorldDir(mouseNDC) };

	CU::Plane<float> plane = { aPlayer.GetEntity()->GetTransform()->myPosition, { 0, 1, 0 } };
	CU::Vector3f intersectionPoint;
	if (CU::IntersectionPlaneRay(plane, mouseRay, intersectionPoint))
	{
		myDirection = intersectionPoint - aPlayer.GetEntity()->GetTransform()->myPosition;
		myDirection.y = 0.0f;
		myDirection.Normalize();

		aPlayer.GetEntity()->GetTransform()->myRotation = CU::Quaternion::FromDirection(myDirection);
	}

	HurtBoxDesc hbd;
	hbd.CollidesWith = CollisionLayer::Enemy;
	hbd.Layer = CollisionLayer::HurtBoxes;
	hbd.Damage = 100;
	hbd.Position = aPlayer.GetEntity()->GetTransform()->GetPosition();
	hbd.Scale = { 100.f, 100.f, 100.f };
	mySpeedMult = 0;

	AddEvent({ myTimer * 0.1f, [this](PlayerController& aPlayer) {
		mySpeedMult = 2.f;
		} });
	AddEvent({myTimer*0.2f, [this, hbd](PlayerController& aPlayer) {
		myHurtBox = SpawnHurtbox(*aPlayer.GetEntity()->GetScene(), hbd);
		mySpeedMult = 2.f;
		} });
	AddEvent({ myTimer * 0.8f, [this](PlayerController& aPlayer) {mySpeedMult = 0; } });
}

bool RiptideAction::Update(PlayerController& aPlayer, float aDeltaTime)
{
	Action::Update(aPlayer, aDeltaTime);
	myTimer -= aDeltaTime;

	CU::Vector3f newPosition = aPlayer.GetEntity()->GetTransform()->myPosition + (myDirection * aPlayer.myDodgeSpeed * aDeltaTime * mySpeedMult); //TODO: Make dodge speed tweakable
	CU::Rayf straightDown;
	straightDown.InitWithOriginAndDirection(newPosition + CU::Vector3f{ 0.f, 9999.f, 0.f }, { 0, -1, 0 });
	if (aPlayer.myNavmesh->GetNodeFromRay(straightDown, newPosition, &aPlayer.myNavmeshActorHandle->myLastNode) != nullptr)
	{
		CU::Vector3f deltaPosition = newPosition - aPlayer.GetEntity()->GetTransform()->myPosition;
		aPlayer.GetEntity()->GetTransform()->myPosition = newPosition;
	}

	if (myHurtBox)
		myHurtBox->SetPosition(aPlayer.GetEntity()->GetTransform()->GetPosition() + aPlayer.GetEntity()->GetTransform()->GetForwardVector() * 100.f);


	if (myTimer < 0)
	{
		if (myHurtBox)
			myHurtBox->Destroy();
		return true;
	}
	return false;
}

void TridentStrikeAction::OnStart(PlayerController& aPlayer)
{
	aPlayer.GetEntity()->GetComponentHandle<AnimationController>()->GetTree()->SetTrigger("DoAoeAttacking");
	myIsCancelable = false;
}

bool TridentStrikeAction::Update(PlayerController& aPlayer, float aDeltaTime)
{
	AnimationTree* playerAnimTree = aPlayer.GetEntity()->GetComponentHandle<AnimationController>()->GetTree().get();
	return playerAnimTree->GetCurrentAnimationProgress() >= 0.8f;
}

void HideSkewerAction::OnStart(PlayerController& aPlayer)
{
	aPlayer.GetEntity()->GetComponentHandle<AnimationController>()->GetTree()->SetTrigger("DoHideSkewer");
	myIsCancelable = false;
}

bool HideSkewerAction::Update(PlayerController& aPlayer, float aDeltaTime)
{
	AnimationTree* playerAnimTree = aPlayer.GetEntity()->GetComponentHandle<AnimationController>()->GetTree().get();
	return playerAnimTree->GetCurrentAnimationProgress() >= 0.8f;
}

void SerratedGraspAction::OnStart(PlayerController& aPlayer)
{
	auto& animTree = aPlayer.GetEntity()->GetComponentHandle<AnimationController>()->GetTree();
	animTree->SetTrigger("DoSerratedGrasp");
	myDuration = animTree->GetAnimationState("SerratedGraspState").GetDuration();
	myIsCancelable = false;


	HurtBoxDesc hbd;
	hbd.CollidesWith = CollisionLayer::Enemy;
	hbd.Layer = CollisionLayer::HurtBoxes;
	hbd.Damage = 100;
	hbd.Duration = myDuration * (myEndPercent - myStartPercent);
	hbd.Position = aPlayer.GetEntity()->GetTransform()->GetPosition();
	hbd.Scale = { 75.f, 75.f, 75.f };


	AddEvent({ myDuration * myStartPercent, [this, hbd](PlayerController& aPlayer) {
		myHurtBox = SpawnHurtbox(*aPlayer.GetEntity()->GetScene(), hbd);
		} });
}

bool SerratedGraspAction::Update(PlayerController& aPlayer, float aDeltaTime)
{
	Action::Update(aPlayer, aDeltaTime);

	if (myHurtBox && myHurtBox->IsActive())
	{
		CommonUtilities::Vector3f forward = aPlayer.GetEntity()->GetTransform()->GetForwardVector();
		CommonUtilities::Vector3f right = aPlayer.GetEntity()->GetTransform()->GetRightVector();
		float elapsed = myTimeExpired - myDuration * myStartPercent;
		float end = myDuration * (myEndPercent - myStartPercent);
		float angle = (3.14159265f * elapsed/end) - 3.14159264f * .5f;
		CommonUtilities::Vector3f somewhereInFront = forward * cos(angle) + right * sin(angle);

		myHurtBox->SetPosition(aPlayer.GetEntity()->GetTransform()->GetPosition() + somewhereInFront * 200.f);
	}

	return myTimeExpired > myDuration;
}

void OneWayAction::OnStart(PlayerController& aPlayer)
{
}

bool OneWayAction::Update(PlayerController& aPlayer, float aDeltaTime)
{
	if (myStartOneWay)
	{
		if (!myMoveToDone)
		{
			CU::Vector3f startToEndDir = (aPlayer.GetEntity()->GetTransform()->myPosition - myMoveToPosition);
			if (startToEndDir.LengthSqr() - 10000 > 100000)
			{
				aPlayer.GetEntity()->GetComponentHandle<AnimationController>()->GetTree()->SetBool("IsRunning", true);
				startToEndDir = startToEndDir.GetNormalized();
				aPlayer.GetEntity()->GetTransform()->myPosition -= startToEndDir * aPlayer.myNavmeshActorHandle->GetMaxSpeed() * aDeltaTime;
				myTimer = 0;
			}
			else
			{
				aPlayer.GetEntity()->GetTransform()->myPosition = Mathf::Lerp(aPlayer.GetEntity()->GetTransform()->myPosition, myMoveToPosition, myTimer / myDuration);
				aPlayer.GetEntity()->GetComponentHandle<AnimationController>()->GetTree()->SetBool("IsRunning", false);
			}

			if ((aPlayer.GetEntity()->GetTransform()->myPosition - myMoveToPosition).LengthSqr() < 1)
			{

				if (myTimer > 0.666)
				{
					myMoveToDone = true;
					myTimer = 0;
					myDuration = 10;
				}
			}
		}
		else if (!mySlideToDone)
		{
			float deltaHeight = (aPlayer.GetEntity()->GetTransform()->myPosition.y - mySlideToPosition.y);

			if (deltaHeight > mySlideToPosition.y + 100)
			{
				aPlayer.GetEntity()->GetTransform()->myPosition -= CommonUtilities::Vector3f(0, 1, 0) * aPlayer.myNavmeshActorHandle->GetMaxSpeed() * aDeltaTime;
				myTimer = 0;
			}
			else
			{
				aPlayer.GetEntity()->GetTransform()->myPosition = Mathf::Lerp(aPlayer.GetEntity()->GetTransform()->myPosition, mySlideToPosition, myTimer / myDuration);
			}


			if ((aPlayer.GetEntity()->GetTransform()->myPosition - mySlideToPosition).LengthSqr() < 1)
			{
				mySlideToDone = true;
				myTimer = 0;
			}
		}
		else
		{
			return true;
		}

		myTimer += aDeltaTime;
	}
	else
	{
		if (Input::IsKeyPressed(KeyCode::K))
		{
			myStartOneWay = true;
			myIsCancelable = false;
		}
	}

	return false;
}

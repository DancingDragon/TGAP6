    #pragma once
    #include <Scene/Component.h>
    #include <Scene/ComponentPool.h>
    #include <Vector.hpp>
    #include <Navmesh/NavMeshStructs.h>
    #include <AI/Controller/PathFollowingController.h>
    #include <Renderer/UI/UILoader.h>
    #include <Inventory/Invetory.h>
    #include "Components/Actor/NavmeshActor.h"
    #include <vector>
    #include <Scene/Entity.h>
    #include <Scene/EngineComponents/Rigidbody.h>
    #include <Events.h>
    #include <Events/EventBus.hpp>
    #include <functional>
    #include <iterator>
#include <Components/HurtBox.h>
class PlayerStats;
    class PlayerController;

    struct ActionEvent
    {
        float Time;
        std::function<void(PlayerController& aPlayer)> aFunc;
    };


    #include <iostream>
    class Action
    {
    public:
        virtual ~Action() {};
        virtual bool Update([[maybe_unused]] PlayerController& aPlayer, [[maybe_unused]] float aDeltaTime)
        {
            myTimeExpired += aDeltaTime;

            auto it = myEvents.begin();
            while (it != myEvents.end() && it->first <= myTimeExpired) {
                it->second(aPlayer);
                it = myEvents.erase(it);
            }
            return true;
        }
        virtual void OnStart([[maybe_unused]] PlayerController& aPlayer) {};
        virtual bool Cancel([[maybe_unused]] PlayerController& aPlayer) { return true; };
        virtual bool IsCancelable() { return myIsCancelable; };

        void AddEvent(ActionEvent&& anEvent) { myEvents[anEvent.Time] = std::move(anEvent.aFunc); }
    
    protected:
        std::map < float, std::function<void(PlayerController&)>> myEvents;
        float myTimeExpired = 0;
        bool myIsCancelable = true;
    };

    class WalkAction : public Action
    {
    public:
        WalkAction(EntityHandle aTarget = EntityHandle()) : myTarget(aTarget) {};

        bool Update(PlayerController& aPlayer, float aDeltaTime) override;
        void OnStart(PlayerController& aPlayer) override;
        bool Cancel(PlayerController& aPlayer) override;

    private:
        EntityHandle myTarget;
    };

    class DodgeAction : public Action
    {
    public:
        DodgeAction()
        { 
            myIsCancelable = false; 
        }

        bool Update(PlayerController& aPlayer, float aDeltaTime) override;
        void OnStart(PlayerController& aPlayer) override;
        bool Cancel(PlayerController& aPlayer) override;

    private:
        float myEnterDodgeTime;
        CommonUtilities::Vector3f myDirection;
    };

    class MeleeAttackAction : public Action
    {
    public:
        MeleeAttackAction(EntityHandle aTarget = EntityHandle()) : myTarget(aTarget) {};

        bool Update(PlayerController& aPlayer, float aDeltaTime) override;
        void OnStart(PlayerController& aPlayer) override;
        bool Cancel(PlayerController& aPlayer) override;

    private:
        unsigned myAttackIndex;
        EntityHandle myTarget;
        float myTimer;
    };

    class RangedAttackAction : public Action
    {
    public:
        RangedAttackAction(CommonUtilities::Rayf aRay) 
        { 
            myCountdown = 0.f;
            myTarget = {};
            myRay = aRay;
        }

        bool Update(PlayerController& aPlayer, float aDeltaTime) override;
        void OnStart(PlayerController& aPlayer) override;
        bool Cancel(PlayerController& aPlayer) override;

    private:
        CommonUtilities::Vector3f myTarget;
        CommonUtilities::Rayf myRay;
        float myCountdown;
    };

    class WaitAction : public Action
    {
    public:
        WaitAction(float aTime, bool aCancelableStatus = false) 
        {
            myTimer = aTime;
            myIsCancelable = aCancelableStatus;
        }
        bool Update(PlayerController& aPlayer, float aDeltaTime) override;
    private:
        float myTimer;
    };

    class ForceMovePlayer : public Action
    {
    public:
        ForceMovePlayer(const std::string& anAnimation, CommonUtilities::Vector3f aTargetPosition,  bool aCancelableStatus = false)
        {
            myIsCancelable = aCancelableStatus;
            myAnimationName = anAnimation;
            myTargetPosisiton = aTargetPosition;
        }

        void OnStart(PlayerController& aPlayer) override;
        bool Update(PlayerController& aPlayer, float aDeltaTime) override;

    private:
        std::string myAnimationName;
        float myTimer;
        float myDuration;
        CommonUtilities::Vector3f myTargetPosisiton;
    
    };

    //class HurtAction : public Action
    //{
    //public:
    //    HurtAction(bool aCancelableStatus = false) 
    //    {
    //        myIsCancelable = aCancelableStatus;
    //    }
    //    bool Update(PlayerController& aPlayer, float aDeltaTime) override;
    //    void OnStart(PlayerController& aPlayer) override;
    //    
    //
    //private:
    //};

    class DeathAction : public Action
    {
    public:
        DeathAction(bool aCancelableStatus = false) 
        {
            myIsCancelable = aCancelableStatus;
        }
        //bool Update(PlayerController& aPlayer, float aDeltaTime) override;
        void OnStart(PlayerController& aPlayer) override;
        bool Update(PlayerController& aPlayer, float aDeltaTime) override;

    private:
        float myTimer;
    };
    class PickUpPickUpAction : public Action
    {
    public:
        PickUpPickUpAction(EntityHandle aTarget = EntityHandle()) : myTarget(aTarget) {};
        void OnStart(PlayerController& aPlayer) override;

    private:
        EntityHandle myTarget;
    };

    class RiptideAction : public Action
    {
    public:
        RiptideAction() {};
        ~RiptideAction();
        void OnStart(PlayerController& aPlayer) override;
        bool Update(PlayerController& aPlayer, float aDeltaTime) override;

    private:
        ComponentHandle<HurtBox> myHurtBox;
        float myTimer;
        float mySpeedMult;
        CommonUtilities::Vector3f myDirection;
    };
    class TridentStrikeAction : public Action
    {
    public:
        TridentStrikeAction() {};
        void OnStart(PlayerController& aPlayer) override;
        bool Update(PlayerController& aPlayer, float aDeltaTime) override;
    };
    class HideSkewerAction : public Action
    {
    public:
        HideSkewerAction() {};
        void OnStart(PlayerController& aPlayer) override;
        bool Update(PlayerController& aPlayer, float aDeltaTime) override;
    };
    class SerratedGraspAction : public Action
    {
    public:
        SerratedGraspAction() {};
        void OnStart(PlayerController& aPlayer) override;
        bool Update(PlayerController& aPlayer, float aDeltaTime) override;
        float myDuration;
        float myStartPercent = 0.3f;
        float myEndPercent = 0.6f;
        ComponentHandle<HurtBox> myHurtBox;
    };

    class OneWayAction : public Action
    {
    public:
        OneWayAction(CommonUtilities::Vector3f aMoveToPos, CommonUtilities::Vector3f aSlideToPos, bool aCancelableStatus = true)
        {
            myMoveToPosition = aMoveToPos;
            mySlideToPosition = aSlideToPos;
            myIsCancelable = aCancelableStatus;
            myTimer = 0.0f;
            myDuration = 6.66f;
            myStartOneWay = false;
            myMoveToDone = false;
            mySlideToDone = false;
        }
        //bool Update(PlayerController& aPlayer, float aDeltaTime) override;
        void OnStart(PlayerController& aPlayer) override;
        bool Update(PlayerController& aPlayer, float aDeltaTime) override;

    private:
        CommonUtilities::Vector3f myMoveToPosition;
        CommonUtilities::Vector3f mySlideToPosition;
        float myTimer;
        float myDuration;
        bool myStartOneWay;
        bool myMoveToDone;
        bool mySlideToDone;
    };

    class Camera;
    class NavMesh;

    class PlayerController :
        public Component
    {   
        friend Action;
        friend WalkAction;
        friend RangedAttackAction;
        friend MeleeAttackAction;
        friend DodgeAction;
        friend DeathAction;
        friend RiptideAction;
        friend OneWayAction;
    public:
        ~PlayerController() override;

        void Start() override;
        void Update(const float aDeltaTime) override;
        bool Load(const nlohmann::json& someData) override;

        void HandleDoubleClickEquip(int mainInventoryIndex);
        void LoadPlayerSpecficUI();
        void UpdateInventory(const float aDeltaTime);
        void GetInventoryLayout(float& outStartX, float& outStartY, float& outSlotSize, float& outSlotSpacing, int& outColumns);
        void RefreshInventoryUI();
        void AddAction(Action* anAction, bool anAddativeStatus = false);
        bool GetIsUsingInventory();

        const ComponentHandle<PlayerStats> GetStats() const;

        const CU::Rayf& GetLatestRayCast() const { return myLatestRaycast; }

        // TODO: This is only temporary, will be removed. I KNOW.
        std::shared_ptr<MaterialInterface> myUIMaterial;
        std::shared_ptr<MaterialInterface> myHUDMaterial;
        std::shared_ptr<MaterialInterface> myInventoryMaterial;
        std::shared_ptr<MaterialInterface> myInventoryBackgroundMaterial;

        Inventory& GetInventory() { return myPlayerInventory; }
        const Inventory& GetInventory() const { return myPlayerInventory; }
        void DropItem(int inventoryIndex);

    private:
        EntityHandle GetClickedEnemy();
        EntityHandle GetClickedLoot();

        CU::Rayf myLatestRaycast;
        const NavMesh* myNavmesh;

        Inventory myPlayerInventory = 18;
        float myLastClickTime = 0.0f;
        bool myLeftClickHasBeenPressed;
        SpriteInstanceData myInventorySpriteInstance;
        SpriteInstanceData myPlayerEssentialsInstance;
        std::shared_ptr<MaterialInstance> myHarpoonSlotMaterial;
        std::shared_ptr<MaterialInstance> myAmuletSlotMaterial;
        std::shared_ptr<MaterialInstance> myTalismanSlotMaterial;


        ComponentHandle<PlayerStats> myStats;

        ComponentHandle<NavMeshActor> myNavmeshActorHandle;
        CommonUtilities::Vector3f myLatestClick;

        PathFollowingController myPathFollowingController;

        std::vector<Action*> myActionList;
        Action* myCurrentAction;

        float myMeleeAttackRadius;
        float myDodgeTimer;
        float myDodgeCoolDown;
        float myDodgeSpeed;

        std::shared_ptr<MaterialInstance> myHealthMaterial;

        bool myIsUsingInventory;
        ComponentHandle<Rigidbody> myRB;
        CU::Vector3f myRespawnPosition;
        EventBusBinding<CheckPointEvent> myCheckPointEvent;
        EventBusBinding<RespawnEvent> myRespawnEvent;
    };


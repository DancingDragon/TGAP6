#pragma once
#include <Scene/Component.h>
#include <Scene/Animation/AnimationTree.h>

class AnimationController :
    public Component
{
public:
    void Init() override;
    void Update(const float aDeltaTime) override;

    bool Load(const nlohmann::json& someData) override;

    void ResetAnimationTree();

    std::unique_ptr<AnimationTree>& GetTree() { return myTree; }
private:
    std::unique_ptr<AnimationTree> myTree;
};

template<>
struct ComponentTrait<AnimationController>
{
    inline static const int poolBlockSize = 128;
    inline static const int updateOrder = -1000;
    inline static const bool doUpdate = true;
};
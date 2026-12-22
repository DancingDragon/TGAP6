#pragma once
#include <Scene/ComponentPool.h>
#include <Renderer/RHI/Objects/Mesh.h>
#include <Scene/Component.h>
#include "Geometry.h"
#include <Scene/Animation/Animation.h>
#include <unordered_set>
#include <stack>

constexpr int MAX_CONCURRENT_ANIMATIONS = 4;

struct AnimationMask
{
    std::unordered_set<std::string> bones;
};

CommonUtilities::Matrix4f LerpBoneTransforms(CommonUtilities::Matrix4f aA, CommonUtilities::Matrix4f aB, float aFactor);

class Animator : public Component
{
public:

    void Init() override;

    void Update(float aDeltatime) override;

	void UpdateAnimation(float aDeltaTime, const Mesh::Skeleton& aSkeleton, CommonUtilities::Matrix4f* outBoneTransforms);
	void SetAnimation(std::shared_ptr<Animation> aAnimation, float aCrossFadeDurationS = 0.0f, int aStartFrame = 0);
    void SetOverlayAnimation(std::shared_ptr<Animation> aAnimation, float aCrossFadeDurationS = 0.0f);
    void SetAnimationMask(AnimationMask aAnimationMask);

    bool Load([[maybe_unused]]const nlohmann::json& someData) override { return true; };

    bool IsFinished(float aExitBlend = 0.0f) const;
    bool IsLoopFinished() const;
    int GetFrame() const;

    float GetAnimationProgress() const { return myStates[0].currentTime / myStates[0].animation->duration; }
    float GetAnimationDuration() const { return myStates[0].animation->duration; }
private:
    struct AnimationState
    {
        CommonUtilities::Matrix4f GetBoneTransform(const std::string& aBoneName);

        std::shared_ptr<Animation> animation;
        float currentTime;

        float crossFadeTime;
        float crossFadeDuration;

        const Animation::Frame* frame;
        const Animation::Frame* nextFrame;

        float nextFrameBlendFactor;
    };

    void UpdateStates(AnimationState aStates[MAX_CONCURRENT_ANIMATIONS], float aDeltaTime);
    CommonUtilities::Matrix4f ComputeLayerBoneTransform(AnimationState aStates[MAX_CONCURRENT_ANIMATIONS], const std::string& aBoneName);

    // For cross-fading between having an overlay and not having one.
    // They're NOT for cross-fading between different overlay animations.
    float myOverlayCrossFadeTime = 0;
    float myOverlayCrossFadeDuration = 0;
    bool myOverlayCrossFadeIsReversed = false;

    bool myFinishedOneLoop;

    AnimationState myStates[MAX_CONCURRENT_ANIMATIONS] = {};
    AnimationState myOverlayStates[MAX_CONCURRENT_ANIMATIONS] = {};
    AnimationMask myMask = {};

    ComponentHandle<Geometry> myGeometry;
};

template<>
struct ComponentTrait<Animator>
{
    inline static const int poolBlockSize = 128;
    inline static const int updateOrder = 0;
    inline static const bool doUpdate = false;
};
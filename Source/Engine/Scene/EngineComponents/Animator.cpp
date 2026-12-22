#include <Engine.pch.h>
#include "Animator.h"
#include "Geometry.h"
#include "Quaternion.h"
#include <Scene/Entity.h>
#include <GameTime.h>
using Skeleton = Mesh::Skeleton;
using Bone = Mesh::Skeleton::Bone;
using namespace CommonUtilities;

void Animator::Init()
{
    myGeometry = GetEntity()->GetComponentHandle<Geometry>();
    myGeometry->animationData = new Matrix4f[128];
}

//void Animator::Update()
void Animator::Update(float aDeltatime)
{
    if (myGeometry && myGeometry->GetVisible())
    //if (myGeometry)
    {
        UpdateAnimation(Time::GetDeltaTime(), myGeometry->mesh->GetSkeleton(), myGeometry->animationData);
    }
}

void Animator::UpdateAnimation(float aDeltaTime, const Mesh::Skeleton& aSkeleton, Matrix4f* outBoneTransforms)
{
    UpdateStates(myStates, aDeltaTime);
    UpdateStates(myOverlayStates, aDeltaTime);

    if (myOverlayCrossFadeDuration != 0)
    {
        myOverlayCrossFadeTime += aDeltaTime * (myOverlayCrossFadeIsReversed ? -1 : 1);

        if (myOverlayCrossFadeTime > myOverlayCrossFadeDuration)
        {
            myOverlayCrossFadeDuration = 0;
        } 

        if (myOverlayCrossFadeTime < 0)
        {
            myOverlayCrossFadeDuration = 0;
            for (auto& state : myOverlayStates) state = {};
        }
    }

	struct Item
	{
		unsigned index;
		Matrix4f transform;
	};
	Item stack[128];

    stack[0].index = 0;
	stack[0].transform = Matrix4f::Identity;
	unsigned stackPointer = 1;

	while (stackPointer > 0)
	{
		--stackPointer;
		unsigned boneIndex = stack[stackPointer].index;
		Matrix4f parentTransform = stack[stackPointer].transform;
        if (aSkeleton.bones.size() <= boneIndex)
            break;
		const Bone& bone = aSkeleton.bones[boneIndex];

        bool isLayered = false;

        Matrix4f overlayTransform = Matrix4f::Identity;
        if (myMask.bones.contains(bone.name) && myOverlayStates[0].animation != nullptr)
        {
            overlayTransform = ComputeLayerBoneTransform(myOverlayStates, bone.name);
            isLayered = true;
        }

        Matrix4f transform = ComputeLayerBoneTransform(myStates, bone.name);

        if (isLayered)
        {
            float overlayWeight = 1;
            if (myOverlayCrossFadeDuration != 0)
            {
                overlayWeight = myOverlayCrossFadeTime / myOverlayCrossFadeDuration;
            }

            parentTransform = LerpBoneTransforms(transform, overlayTransform, overlayWeight) * parentTransform;
        }
        else
        {
            parentTransform = transform * parentTransform;
        }

		outBoneTransforms[boneIndex] = bone.bindPoseInverse * parentTransform;

		for (unsigned childIndex : bone.children)
		{
			stack[stackPointer].index = childIndex;
			stack[stackPointer].transform = parentTransform;
			++stackPointer;
		}
	}
}

void Animator::SetAnimation(std::shared_ptr<Animation> aAnimation, float aCrossFadeDurationS, int aStartFrame)
{
    for (int animationIndex = MAX_CONCURRENT_ANIMATIONS - 1; animationIndex > 0; animationIndex--)
    {
        if (aCrossFadeDurationS == 0)
        {
            myStates[animationIndex] = {};
        }
        else
        {
            myStates[animationIndex] = myStates[animationIndex - 1];
        }
    }

    const int startFrame = aStartFrame >= 0 ? aStartFrame : static_cast<int>(aAnimation->frames.size()) + aStartFrame;

    myStates[0] =
    {
        .animation = aAnimation,
        .currentTime = startFrame * (aAnimation->duration / aAnimation->frames.size()),
        .crossFadeDuration = aCrossFadeDurationS,
    };
    myFinishedOneLoop = false;
}

void Animator::SetOverlayAnimation(std::shared_ptr<Animation> aAnimation, float aCrossFadeDurationS)
{
    if (myOverlayStates[0].animation == nullptr || myOverlayCrossFadeDuration != 0)
    {
        myOverlayCrossFadeDuration = aCrossFadeDurationS;
        myOverlayCrossFadeTime = 0;
        myOverlayCrossFadeIsReversed = false;
    }

    if (aAnimation == nullptr)
    {
        if (aCrossFadeDurationS != 0)
        {
            myOverlayCrossFadeDuration = aCrossFadeDurationS;
            myOverlayCrossFadeTime = aCrossFadeDurationS;
            myOverlayCrossFadeIsReversed = true;
        }
        else
        {
            myOverlayStates[0].animation = nullptr;
        }
    }
    else
    {
        for (int animationIndex = MAX_CONCURRENT_ANIMATIONS - 1; animationIndex > 0; animationIndex--)
        {
            if (aCrossFadeDurationS == 0)
            {
                myOverlayStates[animationIndex] = {};
            }
            else
            {
                myOverlayStates[animationIndex] = myOverlayStates[animationIndex - 1];
            }
        }

        myOverlayStates[0] =
        {
            .animation = aAnimation,
            .crossFadeDuration = aCrossFadeDurationS,
        };
    }
}

void Animator::SetAnimationMask(AnimationMask aAnimationMask)
{
    myMask = aAnimationMask;
}

bool Animator::IsFinished(float aExitBlend) const
{
    if (aExitBlend > 0.f)
    {
        return myStates[0].currentTime + aExitBlend > myStates[0].animation->duration || myFinishedOneLoop;
    }

    return myFinishedOneLoop;
}

bool Animator::IsLoopFinished() const
{
    const float tolerance = 0.05f;
    return myFinishedOneLoop && myStates[0].currentTime < tolerance;
}

int Animator::GetFrame() const
{
    int frame = (myStates[0].currentTime / myStates[0].animation->duration) * myStates[0].animation->frames.size();
    return frame;
}

Matrix4f Animator::AnimationState::GetBoneTransform(const std::string& aBoneName)
{
    if (!frame || !frame->transforms.contains(aBoneName)) return Matrix4f::Identity;

    return LerpBoneTransforms(
            frame->transforms.at(aBoneName),
            nextFrame->transforms.at(aBoneName),
            nextFrameBlendFactor);
}

void Animator::UpdateStates(AnimationState aStates[MAX_CONCURRENT_ANIMATIONS], float aDeltaTime)
{
    for (int animationIndex = 0; animationIndex < MAX_CONCURRENT_ANIMATIONS; animationIndex++)
    {
        auto& state = aStates[animationIndex];

        if (state.animation == nullptr) continue;

        state.currentTime += aDeltaTime;

        while (state.currentTime > state.animation->duration)
        {
            state.currentTime -= state.animation->duration;

            myFinishedOneLoop = true;
        }

        state.crossFadeTime = std::min(state.crossFadeTime + aDeltaTime, state.crossFadeDuration);

        float frameDuration = 1.0f / state.animation->framesPerSecond;
        size_t frameIndex = static_cast<size_t>(state.currentTime / frameDuration);
        state.frame = &state.animation->frames[frameIndex];

        float lastFrameStartTime = frameIndex * frameDuration;
        float timeSinceLastFrameStarted = state.currentTime - lastFrameStartTime;
        state.nextFrameBlendFactor = timeSinceLastFrameStarted / frameDuration;

        size_t nextFrameIndex = (frameIndex + 1) % state.animation->frames.size();
        state.nextFrame = &state.animation->frames[nextFrameIndex];
    }
}

Matrix4f Animator::ComputeLayerBoneTransform(AnimationState aStates[MAX_CONCURRENT_ANIMATIONS], const std::string& aBoneName)
{
    bool evictionQueued = false;
    int smallestIndexToEvict = INT_MAX;

    int lastIndex = 0;
    for (int animationIndex = 0; animationIndex < 3; animationIndex++)
    {
        if (aStates[animationIndex + 1].animation == nullptr) break;
        lastIndex++;
    }

    Matrix4f transform = aStates[lastIndex].GetBoneTransform(aBoneName);
    for (int animationIndex = lastIndex - 1; animationIndex >= 0; animationIndex--)
    {
        auto& state = aStates[animationIndex];
        float weight = 1 - state.crossFadeTime / state.crossFadeDuration;

        if (weight < 1e-5f)
        {
            evictionQueued = true;
            smallestIndexToEvict = std::min(smallestIndexToEvict, animationIndex + 1);
        }

        transform = LerpBoneTransforms(state.GetBoneTransform(aBoneName), transform, weight);
    }

    if (evictionQueued)
    {
        for (int animationIndex = smallestIndexToEvict; animationIndex < MAX_CONCURRENT_ANIMATIONS; animationIndex++)
        {
            aStates[animationIndex] = {};
        }
    }

    return transform;
}

Matrix4f LerpBoneTransforms(Matrix4f aA, Matrix4f aB, float aFactor)
{
    Vector3f translationA = aA.GetRow(3).ToXYZ();
    Vector3f translationB = aB.GetRow(3).ToXYZ();

    Matrix4f rotation = Quaternion::Slerp(
            Quaternion::FromDirection(aA.GetRow(2).ToXYZ(), aA.GetRow(1).ToXYZ()),
            Quaternion::FromDirection(aB.GetRow(2).ToXYZ(), aB.GetRow(1).ToXYZ()),
            aFactor).ToMatrix4x4();

    Vector3f translation = translationA * (1 - aFactor) + translationB * aFactor;

    Matrix4f translationMatrix = Matrix4f(1);
    translationMatrix(4, 1) = translation.x;
    translationMatrix(4, 2) = translation.y;
    translationMatrix(4, 3) = translation.z;

    return rotation * translationMatrix;
}

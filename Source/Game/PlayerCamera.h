#pragma once
#include <Engine/Scene/Entity.h>
#include <Transform.h>
#include <Quaternion.h>

class Camera;

class PlayerCamera
{
	public:
		PlayerCamera();
		~PlayerCamera();

		void Init(Camera* aCamera);
		void Update();
		void SetEntityPointer(Entity* anEntityPointer);
		CommonUtilities::Vector3f GetPosition() const;
		Camera* GetCamera();
	
	private:
		Transform myTransform;
		CommonUtilities::Vector3f myDeltaVectorPosition;
		CommonUtilities::Vector3f myBaseRotation;
		Entity* myEntityPointer = nullptr;
		Camera* myCamera = nullptr;

		const float myDistanceToPlayer = 16.0f * 48.f;
};
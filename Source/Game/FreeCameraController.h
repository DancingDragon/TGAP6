#pragma once
#include <Vector3.hpp>
#include <Quaternion.h>
#include <Scene/Entity.h>
class Camera;

class FreeCameraController
{
public:
	FreeCameraController();
	~FreeCameraController();

	void Init(Camera*);
	void Update();

	CommonUtilities::Vector3f GetLookDirection() const;
	CommonUtilities::Vector3f GetPosition() const;

	void SetFocus(Entity* anEntity);

	Camera* GetCamera();
private:
	float myRotationX = 0.f;
	float myRotationY = 0.f;
	CommonUtilities::Vector3f myPosition;
	CommonUtilities::Quaternion myRotation;

	float myMoveSpeed = 1000.f;
	float myLookSpeed = 1.f;
	Camera* myCamera = nullptr;
	Entity* myFocus = nullptr;
};
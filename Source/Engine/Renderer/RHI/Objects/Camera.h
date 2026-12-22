#pragma once
#include "CommonUtilities/Matrix.hpp"
#include <Quaternion.h>

class Camera
{

public:
	Camera();
	~Camera();
	void Init(float aVerticalFOVInRadians, CommonUtilities::Vector2f aSize, float aNear, float aFar);
	void SetPerspective(float aVerticalFOVInRadians, float aAspectRatio, float aNear, float aFar);
	void SetOrthographic(CommonUtilities::Vector2f aSize, float aNear, float aFar);

	void SetPosition(CommonUtilities::Vector3f aPosition);
	void Translate(CommonUtilities::Vector3f aTranslation);
	void LookAt(CommonUtilities::Vector3f aTarget, CommonUtilities::Vector3f aUp = CommonUtilities::Vector3f::up);
	void Rotate(CommonUtilities::Vector3f aEulerInRadians);
	void SetRotation(CommonUtilities::Vector3f aEulerInRadians);

	const CommonUtilities::Matrix4f& GetProjection() const;
	CommonUtilities::Matrix4f GetView() const;
	void SetView(const CommonUtilities::Matrix4f& aView);


	CommonUtilities::Vector3f GetNDCToWorldDir(CommonUtilities::Vector2f aScreenPosition) const;

	const CommonUtilities::Vector3f& GetPosition() const { return myPosition; }
	const CommonUtilities::Quaternion& GetRotation() const { return myRotation; }
	const CommonUtilities::Vector2f& GetSize() const { return mySize; }
	float GetNear() const { return myNear; }
	float GetFar() const { return myFar; }

	float DistanceToDepth(float aDistance) const;

private:
	CommonUtilities::Matrix4f myProjection;
	CommonUtilities::Matrix4f myView;
	CommonUtilities::Vector3f myPosition;
	CommonUtilities::Vector3f myDirection;
	CommonUtilities::Vector2f mySize;
	CommonUtilities::Quaternion myRotation;
	float myNear;
	float myFar;
	int myLayers = -1;
	bool myDirty = true;
};
#include <Engine.pch.h>
#include "SpringArmCameraController.h"
#include <Renderer/RHI/Objects/Camera.h>
#include <ResourceSystem/LevelImporter.h>
#include <Matrix.hpp>
#include "Scene/Entity.h"
#include <cmath>


SpringArmCameraController::~SpringArmCameraController()
{
	//delete myCamera;
}

void SpringArmCameraController::InitCamera(Camera* aCamera)
{
    if (aCamera != nullptr)
    {
        myCamera = aCamera;
        myCamera->SetPerspective(myVFovInRadians, 16.f / 9.f, 10, 50000.f);
    }
}

void SpringArmCameraController::Update(const float aDeltaTime)
{
    if (myFocusPoint)
    {
        CU::Vector3f targetPos = myFocusPoint->GetTransform()->myPosition + myOffset;

        float smoothingSpeed = 5.0f;
        float t = 1.0f - std::exp(-smoothingSpeed * aDeltaTime);

        myTransform.myPosition += (targetPos - myTransform.myPosition) * t;
    }

    if (myCamera)
    {
        myCamera->SetPosition(myTransform.myPosition);
        myCamera->SetView(myTransform.GetModelToWorld().GetFastInverse());
    }
}

void SpringArmCameraController::SetFOV(float aHFovInDegrees)
{
    myVFovInRadians = 2 * atan(tan((aHFovInDegrees * Mathf::DegToRad) / 2.0f) * (9.f / 16.f));
}

bool SpringArmCameraController::Load(const nlohmann::json& someData)
{
    //myCamera = new Camera();
    //myCamera->SetPerspective(60.f * Mathf::DegToRad, 16.f / 9.f, 10, 50000.f); //prob shouldnt be hard coded???

    const nlohmann::json& transformValues = someData["Transform"];

    CommonUtilities::Matrix4f matrix = LevelImporter::UnrealToCommonUtilitiesMatrix(transformValues);

	myTransform = matrix;

    float distanceToFocusPoint = someData["ArmLength"].get<float>();

	myOffset = -myTransform.GetForwardVector() * distanceToFocusPoint;
    myTransform.myPosition += myOffset;

    myFocusPoint = GetEntity();

    Camera* sceneCamera = &GetEntity()->GetScene()->GetCamera();
    InitCamera(sceneCamera);

    return true;
}

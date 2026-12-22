#pragma once
#include <Scene/Component.h>
#include <Transform.h>

class Camera;

class SpringArmCameraController :
    public Component
{
public:
    ~SpringArmCameraController() override;

    void InitCamera(Camera* aCamera);
    void Update(const float aDeltaTime) override;
    Camera* GetCamera() {return myCamera;}

    void SetFOV(float aHFovInDegrees);

    bool Load(const nlohmann::json& someData) override;

    const Transform& GetCameraTransform() { return myTransform; }
private:
    float myVFovInRadians;
    Camera* myCamera = nullptr;
    const Entity* myFocusPoint = nullptr;

    CommonUtilities::Vector3<float> myOffset;

    Transform myTransform;
};


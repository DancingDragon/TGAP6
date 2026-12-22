#pragma once
#include <Scene/Component.h>
#include <Vector.hpp>

class Item;

class PickUp : public Component
{

public:
	virtual ~PickUp();

	virtual void Start() override;
	virtual void Update(const float aDeltaTime) override;
	virtual void DrawGizmos() override;
	virtual bool Load(const nlohmann::json& someData) override;

	CommonUtilities::Vector4f GetSphere() const;
	bool RaycastMe(CommonUtilities::Vector3f aOrigin, CommonUtilities::Vector3f aDirection) const;

	float GetRadius() const;
	void SetRadius(float aRadius);

	bool IsHealthPotion() const;

	std::shared_ptr<Item> GetItem() const { return myItem; }
	void SetItem(std::shared_ptr<Item> anItem) { myItem = anItem; }

private:
	//time out befor despawn?
	//click radius?
	//do delete on pickup
	//fall on spawn? play some fx?

	std::shared_ptr<Item> myItem;
	float myRadius = 60;
	bool myIsHealthPotion = false;
};
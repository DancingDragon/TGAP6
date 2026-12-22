#pragma once
#include <Vector.hpp>
#include <Matrix.hpp>
#include <vector>
#include <CommonUtilities.h>

namespace CommonUtilities
{

	void GetFrustumCornersWorldSpace(const Matrix4f& aProj, const Matrix4f& aView, std::vector<Vector4f>& outCorners);


class Frustum
{
public:
	static constexpr int TOP = 0;
	static constexpr int LEFT = 1;
	static constexpr int RIGHT = 2;
	static constexpr int BOTTOM = 3;
	static constexpr int FAR_ = 4;
	static constexpr int NEAR_ = 5;

	//void SetFromMatrix2(const Matrix4f& aPerspective, bool aNormalize = true);
	void SetFromMatrix(const Matrix4f& aPerspective, bool aNormalize = true);
	bool Intersect(Vector4f aSphere) const;
	bool Intersect(AABB aAABB) const;
	Vector4f myPlanes[6]; 
private:
};
}
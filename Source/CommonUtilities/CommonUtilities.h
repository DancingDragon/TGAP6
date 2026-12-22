#pragma once
#include "Math.hpp"
#include "RandomUtil.h"
#include "StringHelpers.h"
#include "Vector.hpp"
#include "Matrix.hpp"
#include "AABB3D.hpp"
#include "Sphere.hpp"
#include "Ray.hpp"

namespace CommonUtilities
{
	//using AABB = AABB3D<float>;
	using Spheref = Sphere<float>;
	using Rayf = Ray<float>;
	//using Vector2ui = Vector2<unsigned int>;
	//using Vector2i = Vector2<int>;
}

//namespace cu = CommonUtilities;
#pragma once
#include <Vector.hpp>
namespace CommonUtilities {

	template<typename T>
	class OBB3D
	{

	public:


		OBB3D();
		OBB3D(const Vector3<T>& aCenter, const Vector3<T>& aExtents, const Vector3<T>& aRight, const Vector3<T>& aUp, const Vector3<T>& aForward);
		
		//
		const Vector3<T>& GetCenter() const { return myCenter; }
		const Vector3<T>& GetExtents() const { return myExtents; }
		const Vector3<T>& GetRight() const { return myRight; }
		const Vector3<T>& GetUp() const { return myUp; }
		const Vector3<T>& GetForward() const { return myForward; }
		


		Vector3<T> SupportPoint(const Vector3<T>& aDirection) const;


	private:
		Vector3<T> myCenter;
		Vector3<T> myExtents;
		Vector3<T> myRight;
		Vector3<T> myUp;
		Vector3<T> myForward;
	};


	// *********** IMPLEMENTATION ***********

	template<typename T>
	inline OBB3D<T>::OBB3D() 
		: myCenter(0, 0, 0)
		, myExtents(1, 1, 1)
		, myRight(1, 0, 0)
		, myUp(0, 1, 0)
		, myForward(0, 0, 1)
	{

	}

	template<typename T>
	inline OBB3D<T>::OBB3D(const Vector3<T>& aCenter, const Vector3<T>& aExtents, const Vector3<T>& aRight, const Vector3<T>& aUp, const Vector3<T>& aForward)
		: myCenter(aCenter)
		, myExtents(aExtents)
		, myRight(aRight)
		, myUp(aUp)
		, myForward(aForward)
	{

	}

	template<typename T>
	inline Vector3<T> OBB3D<T>::SupportPoint(const Vector3<T>& aDirection) const
	{
		Vector3<T> support{};
		float e = aDirection.Dot(myRight);
		if (e > 0)
		{
			support += myRight * myExtents.x;
		}
		else
		{
			support -= myRight * myExtents.x;
		}
		e = aDirection.Dot(myUp);
		if (e > 0)
		{
			support += myUp * myExtents.y;
		}
		else
		{
			support -= myUp * myExtents.y;
		}
		e = aDirection.Dot(myForward);
		if (e > 0)
		{
			support += myForward * myExtents.z;
		}
		else
		{
			support -= myForward * myExtents.z;
		}
		return support + myCenter;
	}

}
#pragma once
#include "Vector.hpp"

namespace CommonUtilities
{
	template<typename T>
	class Simplex
	{
	public:
		Simplex(std::initializer_list<Vector3<T>> aValues);
		void AddPoint(const Vector3<T>& aPoint);
		size_t Size() const;
		Vector3<T>& operator[](int i);

		Vector3<T> GetPointClosestToOrigin() const;

		auto begin() const;
		auto end() const;
	private:
		Vector3<T> myPoints[4];
		size_t mySize;
	};



	template<typename T>
	inline Simplex<T>::Simplex(std::initializer_list<Vector3<T>> aValues):mySize(0)
	{
		for (const Vector3<T>& point : aValues)
		{
			myPoints[mySize++] = point;
		}
	}
	template<typename T>
	inline void Simplex<T>::AddPoint(const Vector3<T>& aPoint)
	{
		myPoints[3] = myPoints[2];
		myPoints[2] = myPoints[1];
		myPoints[1] = myPoints[0];
		myPoints[0] = aPoint;
		if (mySize < 4)
		{
			mySize++;
		}
	}

	template<typename T>
	inline size_t Simplex<T>::Size() const
	{
		return mySize;
	}

	template<typename T>
	inline Vector3<T>& Simplex<T>::operator[](int i) { return myPoints[i]; }

	template<typename T>
	inline Vector3<T> Simplex<T>::GetPointClosestToOrigin() const
	{
		float dist = myPoints[0].LengthSqr();
		Vector3<T> closest = myPoints[0];
		for (size_t i = 1; i < mySize; i++)
		{
			float nextDist = myPoints[i].LengthSqr();
			if (nextDist < dist)
			{
				dist = nextDist;
				closest = myPoints[i];
			}
		}
		//outDistance = std::sqrt(dist);
		return closest;
	}

	template<typename T>
	inline auto Simplex<T>::begin() const { return myPoints; }

	template<typename T>
	inline auto Simplex<T>::end() const { return myPoints + mySize; }
}

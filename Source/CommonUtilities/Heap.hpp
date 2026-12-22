#pragma once
#include <vector>
#include <cassert>
namespace CommonUtilities
{
	template <class T>
	class MaxHeap
	{
	public:
		MaxHeap();
		~MaxHeap();

		int GetSize() const;

		void Enqueue(const T& aElement);

		const T& GetTop() const;

		T Dequeue();

	private:
		std::vector<T> myData;
	};

	template <class T>
	class MinHeap
	{
	public:
		MinHeap();
		~MinHeap();

		int GetSize() const;

		void Enqueue(const T& aElement);

		const T& GetTop() const;

		T Dequeue();

	private:
		std::vector<T> myData;
	};

	template<typename T>
	inline MaxHeap<T>::MaxHeap()
	{
	}
	template<typename T>
	inline MinHeap<T>::MinHeap()
	{
	}

	template<typename T>
	inline MaxHeap<T>::~MaxHeap()
	{
		myData.clear();
	}
	template<typename T>
	inline MinHeap<T>::~MinHeap()
	{
		myData.clear();
	}

	template<typename T>
	inline int MaxHeap<T>::GetSize() const
	{
		return static_cast<int>(myData.size());
	}
	template<typename T>
	inline int MinHeap<T>::GetSize() const
	{
		return static_cast<int>(myData.size());
	}

	template<typename T>
	inline void MaxHeap<T>::Enqueue(const T& aElement)
	{
		myData.push_back(aElement);
		int newElementIdx = GetSize() - 1;

		while (true)
		{
			if (newElementIdx > 0)
			{
				int parentIdx = (newElementIdx - 1) / 2;

				if (myData[parentIdx] < aElement || (!(myData[parentIdx] < aElement) && !(aElement < myData[parentIdx])))
				{
					myData[newElementIdx] = myData[parentIdx];
					myData[parentIdx] = aElement;
					newElementIdx = parentIdx;
				}
				else
				{
					return;
				}
			}
			else
			{
				return;
			}
		}
	}
	template<typename T>
	inline void MinHeap<T>::Enqueue(const T& aElement)
	{
		myData.push_back(aElement);
		int newElementIdx = GetSize() - 1;

		while (true)
		{
			if (newElementIdx > 0)
			{
				int parentIdx = (newElementIdx - 1) / 2;

				if (!(myData[parentIdx] < aElement))
				{
					myData[newElementIdx] = myData[parentIdx];
					myData[parentIdx] = aElement;
					newElementIdx = parentIdx;
				}
				else
				{
					return;
				}
			}
			else
			{
				return;
			}
		}
	}

	template<typename T>
	inline const T& MaxHeap<T>::GetTop() const
	{
		assert(myData.size() > 0 && "Cannot access top element. Heap is empty!\n");
		return myData[0];
	}
	template<typename T>
	inline const T& MinHeap<T>::GetTop() const
	{
		assert(myData.size() > 0 && "Cannot access top element. Heap is empty!\n");
		return myData[0];
	}

	template<typename T>
	inline T MaxHeap<T>::Dequeue()
	{
		assert(myData.size() > 0 && "Cannot dequeue. Heap is empty!\n");

		T dequeuedElement = GetTop();
		int parentIdx = 0;

		myData[parentIdx] = myData.back();
		myData.pop_back();

		while (true)
		{
			int leftChildIdx = 2 * parentIdx + 1;
			int rightChildIdx = 2 * parentIdx + 2;

			if (leftChildIdx < GetSize())
			{
				if (myData[parentIdx] < myData[leftChildIdx] || (rightChildIdx < GetSize() && myData[parentIdx] < myData[rightChildIdx]))
				{
					if (rightChildIdx >= GetSize() || myData[rightChildIdx] < myData[leftChildIdx])
					{
						T parentValue = myData[parentIdx];
						myData[parentIdx] = myData[leftChildIdx];
						myData[leftChildIdx] = parentValue;
						parentIdx = leftChildIdx;
					}
					else
					{
						T parentValue = myData[parentIdx];
						myData[parentIdx] = myData[rightChildIdx];
						myData[rightChildIdx] = parentValue;
						parentIdx = rightChildIdx;
					}
				}
				else
				{
					return dequeuedElement;
				}
			}
			else
			{
				return dequeuedElement;
			}
		}
	}
	template<typename T>
	inline T MinHeap<T>::Dequeue()
	{
		assert(myData.size() > 0 && "Cannot dequeue. Heap is empty!\n");

		T dequeuedElement = GetTop();
		int parentIdx = 0;

		myData[parentIdx] = myData.back();
		myData.pop_back();

		while (true)
		{
			int leftChildIdx = 2 * parentIdx + 1;
			int rightChildIdx = 2 * parentIdx + 2;

			if (leftChildIdx < GetSize())
			{
				if (!(myData[parentIdx] < myData[leftChildIdx]))
				{
					if (rightChildIdx >= GetSize() || (myData[leftChildIdx] < myData[rightChildIdx]))
					{
						T parentValue = myData[parentIdx];
						myData[parentIdx] = myData[leftChildIdx];
						myData[leftChildIdx] = parentValue;
						parentIdx = leftChildIdx;
					}
					else
					{
						T parentValue = myData[parentIdx];
						myData[parentIdx] = myData[rightChildIdx];
						myData[rightChildIdx] = parentValue;
						parentIdx = rightChildIdx;
					}
				}
				else
				{
					return dequeuedElement;
				}
			}
			else
			{
				return dequeuedElement;
			}
		}
	}
}
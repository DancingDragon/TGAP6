#pragma once

template<typename T>
struct Curve
{
	struct KeyValue
	{
		float offset = 0;
		T value = {};
	};

	std::vector<KeyValue> values;


	void AddKey(T aValue, float aOffset)
	{
		values.push_back({ aOffset, aValue });
	}

	T Evaluate(float aT) const
	{
		if (values.empty()) return {};
		if (values.size() == 1) return values[0].value; //make in a nicer way?

		KeyValue low;// { 0.f, {} };
		KeyValue high;// { 1.f, {} };
		for (int i = 0; i < values.size(); i++)
		{
			const auto& keyValue = values[i];
			if (keyValue.offset < aT)
			{
				low = keyValue;

				if ((i + 1) < values.size())
				{
					high = values[i + 1];
				}
				else
				{
					return low.value;
				}
				break;
			}
		}

		float diff = high.offset - low.offset;
		float t = Mathf::InverseLerp(0.0f, diff, aT - low.offset);

		return Mathf::Lerp(low.value, high.value, t);
	}
};
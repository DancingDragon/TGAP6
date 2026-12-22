#pragma once


namespace CommonUtilities
{
	namespace FlatEnums
	{
		template<typename Enum>
		constexpr size_t EnumValue(Enum e)
		{
			return static_cast<size_t>(e);
		}

		template<typename Enum>
		constexpr size_t EnumSize()
		{
			return EnumValue(Enum::Count);
		}

		template<typename Enum1, typename Enum2, size_t Enum2Size = 1024>
		struct CombineEnums
		{
			constexpr size_t operator()(Enum1 e1, Enum2 e2)
			{
				return EnumValue(e1) * Enum2Size + EnumValue(e2);

				//szudzik but it will break if enums are unfrendly, i values set like bitmasks or if you want unique pairs?
				//size_t n = EnumValue(e1);
				//size_t m = EnumValue(e2);
				//if constexpr (n >= m) {
				//	return n * n + n + m;
				//}
				//return m * m + n;
			}

			//constexpr size_t operator()(Enum1 e1, Enum2 e2)
			//{
			//	return EnumValue(e1) * EnumSize<Enum2>() + EnumValue(e2);

			//	//szudzik but it will break if enums are unfrendly, i values set like bitmasks or if you want unique pairs?
			//	//size_t n = EnumValue(e1);
			//	//size_t m = EnumValue(e2);
			//	//if constexpr (n >= m) {
			//	//	return n * n + n + m;
			//	//}
			//	//return m * m + n;
			//}
		};
	}
}
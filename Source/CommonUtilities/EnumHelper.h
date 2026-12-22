#pragma once


//#define DEFINE_ENUM_INV_OPERATOR(Name, Type)			inline Name operator~	 (Name a){			       return static_cast<Name>(~static_cast<Type>(a));}
//#define DEFINE_ENUM_AND_OPERATOR(Name, Type)			inline Name operator&	 (Name a, Name b){	   return static_cast<Name>(static_cast<Type>(a) & static_cast<Type>(b));}
//#define DEFINE_ENUM_OR_OPERATOR(Name, Type)				inline Name operator|	 (Name a, Name b){	   return static_cast<Name>(static_cast<Type>(a) | static_cast<Type>(b));}
//#define DEFINE_ENUM_XOR_OPERATOR(Name, Type)			inline Name operator^	 (Name a, Name b){	   return static_cast<Name>(static_cast<Type>(a) ^ static_cast<Type>(b));}
//#define DEFINE_ENUM_AND_EQUALS_OPERATOR(Name, Type)		inline Name& operator&=(Name& a, Name b){ return reinterpret_cast<Name&>(reinterpret_cast<Type&>(a) &= static_cast<Type>(b));}
//#define DEFINE_ENUM_OR_EQUALS_OPERATOR(Name, Type)		inline Name& operator|=(Name& a, Name b){ return reinterpret_cast<Name&>(reinterpret_cast<Type&>(a) |= static_cast<Type>(b));}
//#define DEFINE_ENUM_XOR_EQUALS_OPERATOR(Name, Type)		inline Name& operator^=(Name& a, Name b){ return reinterpret_cast<Name&>(reinterpret_cast<Type&>(a) ^= static_cast<Type>(b));}
//#define DEFINE_ENUM_CLASS_FLAG_OPERATORS(Name)\
//DEFINE_ENUM_INV_OPERATOR(Name, unsigned)\
//DEFINE_ENUM_AND_OPERATOR(Name, unsigned)\
//DEFINE_ENUM_OR_OPERATOR(Name, unsigned)\
//DEFINE_ENUM_XOR_OPERATOR(Name, unsigned)\
//DEFINE_ENUM_AND_EQUALS_OPERATOR(Name, unsigned)\
//DEFINE_ENUM_OR_EQUALS_OPERATOR(Name, unsigned)\
//DEFINE_ENUM_XOR_EQUALS_OPERATOR(Name, unsigned)\


#define DEFINE_FLAG_OPERATORS(Name) DEFINE_ENUM_CLASS_FLAG_OPERATORS(Name, std::underlying_type_t<Name>)


#define DEFINE_ENUM_CLASS_FLAG_OPERATORS(Name, Type)\
inline Name operator~	 (Name a){			return static_cast<Name>(~static_cast<Type>(a));}	\
inline Name operator&	 (Name a, Name b) { return static_cast<Name>(static_cast<Type>(a) & static_cast<Type>(b)); }	\
inline Name operator|	 (Name a, Name b) { return static_cast<Name>(static_cast<Type>(a) | static_cast<Type>(b)); }	\
inline Name operator^	 (Name a, Name b) { return static_cast<Name>(static_cast<Type>(a) ^ static_cast<Type>(b)); }	\
inline Name& operator&=(Name& a, Name b) { return reinterpret_cast<Name&>(reinterpret_cast<Type&>(a) &= static_cast<Type>(b)); }	\
inline Name& operator|=(Name& a, Name b) { return reinterpret_cast<Name&>(reinterpret_cast<Type&>(a) |= static_cast<Type>(b)); }	\
inline Name& operator^=(Name& a, Name b) { return reinterpret_cast<Name&>(reinterpret_cast<Type&>(a) ^= static_cast<Type>(b)); }	\
//inline bool operator!=(Name a, Type b) { return static_cast<Type>(a) != b; }	\
//inline bool operator==(Name a, Type b) { return static_cast<Type>(a) == b; }	\
//inline bool operator==(const Name& a, const Type& b) { return reinterpret_cast<const Type&>(a) == b; }	\



//inline Flags operator|(Flags a, Flags b)
//{
//	return static_cast<Flags>(static_cast<unsigned>(a) | static_cast<unsigned>(b));
//}
//
//inline Flags operator&(Flags a, Flags b)
//{
//	return static_cast<Flags>(static_cast<unsigned>(a) & static_cast<unsigned>(b));
//}
//inline Flags operator^(Flags a, Flags b)
//{
//	return static_cast<Flags>(static_cast<unsigned>(a) ^ static_cast<unsigned>(b));
//}
//
//inline Flags operator~(Flags a)
//{
//	return static_cast<Flags>(~static_cast<unsigned>(a));
//}
//
//inline Flags& operator|=(Flags& a, Flags b)
//{
//	return reinterpret_cast<Flags&>(reinterpret_cast<unsigned&>(a) |= static_cast<unsigned>(b));
//}
//
//inline Flags& operator&=(Flags& a, Flags b)
//{
//	return reinterpret_cast<Flags&>(reinterpret_cast<unsigned&>(a) &= static_cast<unsigned>(b));
//}
//inline Flags& operator^=(Flags& a, Flags b)
//{
//	return reinterpret_cast<Flags&>(reinterpret_cast<unsigned&>(a) ^= static_cast<unsigned>(b));
//}

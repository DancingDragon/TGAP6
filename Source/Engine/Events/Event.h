#pragma once

#define DECLARE_EVENT(aEventEnumType, aEventEnumEntry) static aEventEnumType GetStaticType() { return aEventEnumType::aEventEnumEntry; }
#define DECLARE_EVENT_ENUM(aEventEnumType, ...) enum class aEventEnumType : unsigned char { Invalid, __VA_ARGS__, Count }

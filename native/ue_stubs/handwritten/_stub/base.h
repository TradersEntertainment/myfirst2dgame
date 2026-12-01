// _stub/base.h - mock-compile support: basic integer types, TCHAR, TEXT and helpers.
// Handwritten (not derivable from docs/ue_api_facts.json). Not an Unreal header: shell code
// must never include anything under _stub/ directly (the uht lint rejects it).
//
// Text modes (selected by mock_compile.sh):
//   default (wide mode): TCHAR is char16_t, TEXT("x") is u"x"  -> narrow/wide mix-ups fail.
//   STUB_FORMAT_MODE:    TCHAR is char,     TEXT("x") is "x"   -> printf format checking.
#pragma once

#include <cstddef>
#include <type_traits>
#include <utility>
#include <initializer_list>

using int8 = signed char;
using uint8 = unsigned char;
using int16 = short;
using uint16 = unsigned short;
using int32 = int;
using uint32 = unsigned int;
using int64 = long long;            // as on Windows (LLP64): %lld, never %ld
using uint64 = unsigned long long;
using ANSICHAR = char;
using UTF8CHAR = char;

#ifdef STUB_FORMAT_MODE
using TCHAR = char;
#define TEXT(x) x
#else
using TCHAR = char16_t;
#define STUB_WIDEN2(x) u##x
#define TEXT(x) STUB_WIDEN2(x)
#endif

// Default arguments of engine functions are replaced by stub_def<T>() so that the stubs do not
// have to declare every engine constant a default value mentions. Declared only (syntax-only).
template <class T> T stub_def() noexcept;

namespace stub_detail
{
	// Arguments allowed through a C variadic log / Printf call (wide mode check).
	template <class T>
	inline constexpr bool is_vararg_ok_v =
		std::is_arithmetic_v<std::decay_t<T>> || std::is_pointer_v<std::decay_t<T>> ||
		std::is_enum_v<std::decay_t<T>> || std::is_null_pointer_v<std::decay_t<T>>;

	// A template parameter that is exactly one type (no implicit conversion). For engine functions the facts
	// know in ONE argument-type form only, because that is the only form a real build compiled (PC rounds 9
	// and 11: FMath::Max3 and FMath::Fmod with float). Another argument type fails here until a real build
	// proves it and the facts say so.
	template <class T, class Exact>
	concept exactly = std::is_same_v<T, Exact>;
}

// TEnumAsByte (Containers/EnumAsByte.h, pulled in by CoreMinimal / every engine header that
// declares a TEnumAsByte member). Only the enum constructor / conversion are modelled.
template <class TEnum>
class TEnumAsByte
{
public:
	TEnumAsByte() : Value(0) {}
	TEnumAsByte(TEnum InValue) : Value(static_cast<uint8>(InValue)) {}
	operator TEnum() const { return static_cast<TEnum>(Value); }

private:
	uint8 Value;
};

// INDEX_NONE (facts entry CoreMiscDefines, KNOWN; Misc/CoreMiscDefines.h in the engine, reached through
// CoreMinimal.h). Same shape as the engine's: an unnamed enum.
enum { INDEX_NONE = -1 };

// UE_BUILD_SHIPPING (facts entry BuildMacros; v1.0 sprint, 2026-12-01). UnrealBuildTool defines it for every
// translation unit: 1 in a Shipping build, 0 otherwise; the real build compiled both (#if !UE_BUILD_SHIPPING around the
// debug keys and the still switches). The mock compile checks the non-shipping branch (-DUE_BUILD_SHIPPING=1 selects
// the other). The other configuration macros are not in the facts and stay undefined: an #if on them fails (-Wundef).
#ifndef UE_BUILD_SHIPPING
#define UE_BUILD_SHIPPING 0
#endif

// UObject class handle (opaque).
class UClass;
class UScriptStruct;

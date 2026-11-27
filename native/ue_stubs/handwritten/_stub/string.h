// _stub/string.h - FString, FStringView, FName, FText (handwritten; members limited to the facts
// entries FString, FName, FText in docs/ue_api_facts.json). Declarations only.
//
// Printf: in STUB_FORMAT_MODE it is a C variadic function with a printf format attribute (so
// "%s" with an FString object, "%d" with int64 / double, missing arguments ... fail). In wide
// mode it is a variadic template that rejects class-type arguments (FString without '*').
#pragma once

#include "_stub/base.h"
#include "_stub/containers.h"

namespace ESearchCase
{
	enum Type
	{
		CaseSensitive,
		IgnoreCase,
	};
}

namespace ESearchDir
{
	enum Type
	{
		FromStart,
	};
}

class FString
{
public:
	FString();
	FString(const FString& Other);
	FString(FString&& Other);
	FString& operator=(const FString& Other);
	FString& operator=(FString&& Other);
	~FString();

	FString(const TCHAR* Str);
	FString(int32 InCount, const TCHAR* InSrc);

	int32 Len() const;
	bool IsEmpty() const;
	const TCHAR* operator*() const;

#ifdef STUB_FORMAT_MODE
	static FString Printf(const TCHAR* Fmt, ...) __attribute__((format(printf, 1, 2)));
#else
	template <std::size_t N, class... Types>
	static FString Printf(const TCHAR (&Fmt)[N], [[maybe_unused]] Types... Args)
	{
		static_assert((stub_detail::is_vararg_ok_v<Types> && ...),
			"FString::Printf: argument is not a number/pointer/enum (FString needs *Str)");
		return stub_printf_impl(Fmt);
	}
	static FString stub_printf_impl(const TCHAR* Fmt);
#endif

	static FString FromInt(int32 Num);
	static FString SanitizeFloat(double InFloat, const int32 InMinFractionalDigits = 1);
	bool Equals(const FString& Other, ESearchCase::Type SearchCase = ESearchCase::CaseSensitive) const;
	bool StartsWith(const FString& InPrefix, ESearchCase::Type SearchCase = ESearchCase::IgnoreCase) const;
	bool Contains(const FString& SubStr, ESearchCase::Type SearchCase = ESearchCase::IgnoreCase,
		ESearchDir::Type SearchDir = ESearchDir::FromStart) const;
	FString ToLower() const;
	int32 ParseIntoArray(TArray<FString>& OutArray, const TCHAR* pchDelim, bool InCullEmpty = true) const;
	FString TrimStartAndEnd() const;
	FString& operator+=(const FString& Str);
	FString& operator+=(const TCHAR* Str);

	friend FString operator+(const FString& A, const FString& B);
	friend FString operator+(const FString& A, const TCHAR* B);
	friend FString operator+(const TCHAR* A, const FString& B);
	friend bool operator==(const FString& A, const FString& B);
	friend bool operator==(const FString& A, const TCHAR* B);
	friend bool operator!=(const FString& A, const FString& B);
	friend bool operator!=(const FString& A, const TCHAR* B);
	friend FString operator/(const FString& A, const FString& B);
	friend FString operator/(const FString& A, const TCHAR* B);
};

// FStringView (Containers/StringView.h via CoreMinimal): only as a parameter type.
class FStringView
{
public:
	FStringView(const FString& Str);
	FStringView(const TCHAR* Str);
};

enum EName : uint32
{
	NAME_None = 0,
};

class FName
{
public:
	FName(const TCHAR* Name);
	FName(EName N);
	FString ToString() const;
	bool IsNone() const;
};

class FText
{
public:
	static FText FromString(const FString& String);
	static FText FromString(FString&& String);
	const FString& ToString() const;
	static const FText& GetEmpty();
};

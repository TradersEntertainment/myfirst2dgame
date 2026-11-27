// Containers/StringConv.h - UTF-8 <-> TCHAR conversion (facts entry "StringConv", KNOWN).
// Handwritten. Only the members listed in the facts are declared.
#pragma once

#include "CoreMinimal.h"

class FTCHARToUTF8
{
public:
	FTCHARToUTF8(const TCHAR* Source);
};

class FUTF8ToTCHAR
{
public:
	FUTF8ToTCHAR(const ANSICHAR* Source, int32 SourceLen);
	const TCHAR* Get() const;
	int32 Length() const;
};

namespace stub_conv
{
	TCHAR* utf8_to_tchar(const ANSICHAR* Str);
	ANSICHAR* tchar_to_utf8(const TCHAR* Str);
}

// Like the engine macros, both return pointers into temporaries (never store them).
#define UTF8_TO_TCHAR(str) ::stub_conv::utf8_to_tchar((const ANSICHAR*)(str))
#define TCHAR_TO_UTF8(str) ::stub_conv::tchar_to_utf8((const TCHAR*)(str))

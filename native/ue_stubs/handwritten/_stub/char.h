// _stub/char.h - TChar / FChar (Misc/Char.h; handwritten; members limited to the facts entry FChar in
// docs/ue_api_facts.json). Reached through CoreMinimal.h, as in the engine. Declarations only.
#pragma once

#include "_stub/base.h"

template <typename CharType>
struct TChar
{
	static bool IsAlnum(CharType Char);   // Runtime/Core/Public/Misc/Char.h:219 (5.8.4)
};

using FChar = TChar<TCHAR>;

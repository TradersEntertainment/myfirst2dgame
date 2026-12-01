// SunturnLoc.h - the player's language for the shell's own text (Turkish first, English second).
//
// The AYARLAR (settings) screen sets it. Every player-facing string of the feel lab is written as a
// pair of TEXT() literals (non-ASCII letters as \u escapes) and picked here, so a change shows on the
// very next frame. Turkish is the default: it is the owner's language.
#pragma once

#include "CoreMinimal.h"

namespace SunturnLoc
{
	// 0 = Turkish, 1 = English.
	int32 GetLanguage();
	void SetLanguage(int32 Language);

	inline bool IsEnglish()
	{
		return GetLanguage() == 1;
	}

	// The string of the current language.
	inline const TCHAR* Tx(const TCHAR* Tr, const TCHAR* En)
	{
		return IsEnglish() ? En : Tr;
	}

	// The same for data strings (chapter files: "<key>" and "<key>_en"; an empty English one falls back).
	inline const FString& Pick(const FString& Tr, const FString& En)
	{
		return (IsEnglish() && !En.IsEmpty()) ? En : Tr;
	}
}

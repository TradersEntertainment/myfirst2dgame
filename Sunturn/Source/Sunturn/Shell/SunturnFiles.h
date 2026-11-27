// SunturnFiles.h - small helpers for reading the plain data files in Content/Sunturn/Data.
//
// All text files are UTF-8. Numbers are always parsed with our own code, never with C runtime
// functions, because the owner's PC uses a Turkish locale (decimal comma, dotless i) which
// breaks atof / sscanf style parsing.
#pragma once

#include "CoreMinimal.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"

#include "Shell/SunturnSpace.h"

namespace SunturnFiles
{
	// <Project>/Content/Sunturn/Data/ (forward slashes, trailing slash).
	FString DataDir();

	// Reads a whole file and decodes it as UTF-8 (a UTF-8 byte-order mark is skipped).
	bool ReadUtf8File(const FString& FullPath, FString& OutText);

	// Reads and parses a JSON file whose top level is an object.
	// On failure OutError says why ("missing", "not valid JSON").
	bool LoadJsonObject(const FString& FullPath, TSharedPtr<FJsonObject>& OutObject, FString& OutError);

	// Locale-proof number parser: accepts "6", "6.5", "-0.25", also "6,5" (decimal comma).
	bool ParseFloat(const FString& Text, float& OutValue);

	// "#RRGGBB" or "#RRGGBBAA" -> FColor (sRGB). Returns false for anything else.
	bool ParseHexColor(const FString& Text, FColor& OutColor);

	// Convenience getters on a JSON object; they return Default when the field is missing or
	// has the wrong type (no warnings are printed by the engine for these).
	float GetNumber(const TSharedPtr<FJsonObject>& Obj, const TCHAR* Field, float Default);
	FString GetString(const TSharedPtr<FJsonObject>& Obj, const TCHAR* Field, const FString& Default);
	bool GetBool(const TSharedPtr<FJsonObject>& Obj, const TCHAR* Field, bool Default);

	// Reads [x, y, z] into an S vector. Returns false (and leaves Out alone) when missing.
	bool GetVec3(const TSharedPtr<FJsonObject>& Obj, const TCHAR* Field, FSunturnVecS& Out);

	// Reads an array of strings. Non-string entries are skipped.
	void GetStringArray(const TSharedPtr<FJsonObject>& Obj, const TCHAR* Field, TArray<FString>& Out);
}

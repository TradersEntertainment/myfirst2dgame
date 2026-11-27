// SunturnFiles.h - small helpers for reading the plain data files in Content/Sunturn/Data.
//
// All text files are UTF-8. Numbers are always parsed with our own code, never with C runtime
// functions, because the owner's PC uses a Turkish locale (decimal comma, dotless i) which
// breaks atof / sscanf style parsing.
//
// JSON is parsed with the portable core's own reader (Core/st_json.h, standard C++ only, unit
// tested in native/). The shell therefore needs no engine JSON API at all: the file is read as
// bytes, handed to st::json::parse, and the helpers below turn the values into FString / float.
// A JSON value is passed around as "const st::json::Value*": nullptr means "not there".
#pragma once

#include "CoreMinimal.h"

#include "Core/st_json.h"
#include "Shell/SunturnSpace.h"

#include <string_view>

namespace SunturnFiles
{
	// <Project>/Content/Sunturn/Data/ (forward slashes, trailing slash).
	FString DataDir();

	// UTF-8 bytes (for example a std::string from the JSON reader) -> FString.
	FString Utf8ToString(std::string_view Utf8);

	// Reads and parses a JSON file whose top level is an object. On failure OutError says why
	// ("missing", "could not be read", "not valid JSON (line L, column C: ...)").
	bool LoadJsonFile(const FString& FullPath, st::json::Value& OutRoot, FString& OutError);

	// Locale-proof number parser: accepts "6", "6.5", "-0.25", also "6,5" (decimal comma).
	bool ParseFloat(const FString& Text, float& OutValue);

	// "#RRGGBB" or "#RRGGBBAA" -> FColor (sRGB). Returns false for anything else.
	bool ParseHexColor(const FString& Text, FColor& OutColor);

	// Field access on a JSON object. Obj may be nullptr or not an object: then the field is
	// "missing". Field names are plain ASCII, e.g. GetNumber(Root, "start_hour", 6.5f).
	const st::json::Value* GetObjectField(const st::json::Value* Obj, const char* Field);   // nullptr unless an object
	const st::json::Value* GetArrayField(const st::json::Value* Obj, const char* Field);    // nullptr unless an array

	// These return Default when the field is missing or has the wrong type.
	float GetNumber(const st::json::Value* Obj, const char* Field, float Default);
	FString GetString(const st::json::Value* Obj, const char* Field, const FString& Default);
	bool GetBool(const st::json::Value* Obj, const char* Field, bool Default);

	// Reads [x, y, z] into an S vector. Returns false (and leaves Out alone) when missing.
	bool GetVec3(const st::json::Value* Obj, const char* Field, FSunturnVecS& Out);
	bool ReadVec3(const st::json::Value& Array, FSunturnVecS& Out);   // the same for a bare array value

	// Reads an array of strings. Non-string entries are skipped.
	void GetStringArray(const st::json::Value* Obj, const char* Field, TArray<FString>& Out);
}

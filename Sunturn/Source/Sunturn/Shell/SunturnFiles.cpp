// SunturnFiles.cpp - see SunturnFiles.h.
#include "Shell/SunturnFiles.h"

#include "CoreMinimal.h"
#include "Containers/StringConv.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#include "Core/st_json.h"

#include <cstddef>
#include <string_view>

namespace SunturnFiles
{
	FString DataDir()
	{
		// ProjectContentDir() ends with "/". The operator / joins with exactly one "/".
		FString Dir = FPaths::ProjectContentDir() / TEXT("Sunturn/Data/");
		return Dir;
	}

	FString Utf8ToString(std::string_view Utf8)
	{
		// Our data files are small; anything larger than 2^31 bytes is not one of them.
		if (Utf8.empty() || Utf8.size() > static_cast<std::size_t>(0x7FFFFFFF))
		{
			return FString();
		}
		// FUTF8ToTCHAR converts multi-byte UTF-8 (Turkish letters) to the engine's TCHAR text.
		FUTF8ToTCHAR Converter(Utf8.data(), static_cast<int32>(Utf8.size()));
		return FString(Converter.Length(), Converter.Get());
	}

	bool LoadJsonFile(const FString& FullPath, st::json::Value& OutRoot, FString& OutError)
	{
		OutRoot = st::json::Value();
		OutError = FString();
		if (!FPaths::FileExists(FullPath))
		{
			OutError = TEXT("missing");
			return false;
		}
		TArray<uint8> Bytes;
		if (!FFileHelper::LoadFileToArray(Bytes, *FullPath))
		{
			OutError = TEXT("could not be read");
			return false;
		}
		// The core's parser takes the raw UTF-8 bytes (it skips a byte-order mark itself).
		const std::string_view Text(reinterpret_cast<const char*>(Bytes.GetData()), static_cast<std::size_t>(Bytes.Num()));
		st::json::ParseError ParseFailure;
		if (!st::json::parse(Text, OutRoot, ParseFailure))
		{
			OutError = FString::Printf(TEXT("not valid JSON (line %d, column %d: %s)"),
				static_cast<int32>(ParseFailure.line), static_cast<int32>(ParseFailure.col),
				*Utf8ToString(ParseFailure.message));
			OutRoot = st::json::Value();
			return false;
		}
		if (!OutRoot.is_object())
		{
			OutError = TEXT("not valid here (the top level must be a JSON object { ... })");
			OutRoot = st::json::Value();
			return false;
		}
		return true;
	}

	bool ParseFloat(const FString& Text, float& OutValue)
	{
		// Hand-written on purpose (see the header). Accepts [spaces][sign]digits[.|,digits].
		const TCHAR* P = *Text;
		if (P == nullptr)
		{
			return false;
		}
		while (*P == TEXT(' ') || *P == TEXT('\t'))
		{
			++P;
		}
		double Sign = 1.0;
		if (*P == TEXT('-'))
		{
			Sign = -1.0;
			++P;
		}
		else if (*P == TEXT('+'))
		{
			++P;
		}
		double Value = 0.0;
		int32 Digits = 0;
		while (*P >= TEXT('0') && *P <= TEXT('9'))
		{
			Value = Value * 10.0 + double(*P - TEXT('0'));
			++P;
			++Digits;
		}
		if (*P == TEXT('.') || *P == TEXT(','))
		{
			++P;
			double Place = 0.1;
			while (*P >= TEXT('0') && *P <= TEXT('9'))
			{
				Value += double(*P - TEXT('0')) * Place;
				Place *= 0.1;
				++P;
				++Digits;
			}
		}
		while (*P == TEXT(' ') || *P == TEXT('\t'))
		{
			++P;
		}
		if (Digits == 0 || *P != 0)
		{
			return false;
		}
		OutValue = static_cast<float>(Sign * Value);
		return true;
	}

	static int32 HexDigit(TCHAR C)
	{
		if (C >= TEXT('0') && C <= TEXT('9')) { return int32(C - TEXT('0')); }
		if (C >= TEXT('a') && C <= TEXT('f')) { return int32(C - TEXT('a')) + 10; }
		if (C >= TEXT('A') && C <= TEXT('F')) { return int32(C - TEXT('A')) + 10; }
		return -1;
	}

	bool ParseHexColor(const FString& Text, FColor& OutColor)
	{
		const int32 Length = Text.Len();
		if (Length != 7 && Length != 9)
		{
			return false;
		}
		const TCHAR* P = *Text;
		if (P[0] != TEXT('#'))
		{
			return false;
		}
		int32 Channels[4] = {255, 255, 255, 255};
		const int32 Count = (Length - 1) / 2;
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const int32 Hi = HexDigit(P[1 + Index * 2]);
			const int32 Lo = HexDigit(P[2 + Index * 2]);
			if (Hi < 0 || Lo < 0)
			{
				return false;
			}
			Channels[Index] = Hi * 16 + Lo;
		}
		OutColor = FColor(uint8(Channels[0]), uint8(Channels[1]), uint8(Channels[2]), uint8(Channels[3]));
		return true;
	}

	const st::json::Value* GetObjectField(const st::json::Value* Obj, const char* Field)
	{
		if (Obj == nullptr || !Obj->is_object())
		{
			return nullptr;
		}
		const st::json::Value* Found = Obj->find(Field);
		return (Found != nullptr && Found->is_object()) ? Found : nullptr;
	}

	const st::json::Value* GetArrayField(const st::json::Value* Obj, const char* Field)
	{
		if (Obj == nullptr || !Obj->is_object())
		{
			return nullptr;
		}
		const st::json::Value* Found = Obj->find(Field);
		return (Found != nullptr && Found->is_array()) ? Found : nullptr;
	}

	float GetNumber(const st::json::Value* Obj, const char* Field, float Default)
	{
		if (Obj == nullptr || !Obj->is_object())
		{
			return Default;
		}
		const st::json::Value* Found = Obj->find(Field);
		return (Found != nullptr) ? Found->as_float(Default) : Default;
	}

	FString GetString(const st::json::Value* Obj, const char* Field, const FString& Default)
	{
		if (Obj == nullptr || !Obj->is_object())
		{
			return Default;
		}
		const st::json::Value* Found = Obj->find(Field);
		if (Found == nullptr || !Found->is_string())
		{
			return Default;
		}
		return Utf8ToString(Found->as_string());
	}

	bool GetBool(const st::json::Value* Obj, const char* Field, bool Default)
	{
		if (Obj == nullptr || !Obj->is_object())
		{
			return Default;
		}
		const st::json::Value* Found = Obj->find(Field);
		return (Found != nullptr) ? Found->as_bool(Default) : Default;
	}

	bool ReadVec3(const st::json::Value& Array, FSunturnVecS& Out)
	{
		if (!Array.is_array() || Array.size() < 3)
		{
			return false;
		}
		float Components[3] = {0.0f, 0.0f, 0.0f};
		for (std::size_t Index = 0; Index < 3; ++Index)
		{
			const st::json::Value& Item = Array.at(Index);
			if (!Item.is_number())
			{
				return false;
			}
			Components[Index] = Item.as_float(0.0f);
		}
		Out = FSunturnVecS(Components[0], Components[1], Components[2]);
		return true;
	}

	bool GetVec3(const st::json::Value* Obj, const char* Field, FSunturnVecS& Out)
	{
		const st::json::Value* Values = GetArrayField(Obj, Field);
		return Values != nullptr && ReadVec3(*Values, Out);
	}

	void GetStringArray(const st::json::Value* Obj, const char* Field, TArray<FString>& Out)
	{
		Out.Reset();
		const st::json::Value* Values = GetArrayField(Obj, Field);
		if (Values == nullptr)
		{
			return;
		}
		for (std::size_t Index = 0; Index < Values->size(); ++Index)
		{
			const st::json::Value& Item = Values->at(Index);
			if (Item.is_string())
			{
				Out.Add(Utf8ToString(Item.as_string()));
			}
		}
	}
}

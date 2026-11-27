// SunturnFiles.cpp - see SunturnFiles.h.
#include "Shell/SunturnFiles.h"

#include "CoreMinimal.h"
#include "Containers/StringConv.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace SunturnFiles
{
	FString DataDir()
	{
		// ProjectContentDir() ends with "/". The operator / joins with exactly one "/".
		FString Dir = FPaths::ProjectContentDir() / TEXT("Sunturn/Data/");
		return Dir;
	}

	bool ReadUtf8File(const FString& FullPath, FString& OutText)
	{
		OutText = FString();
		TArray<uint8> Bytes;
		if (!FFileHelper::LoadFileToArray(Bytes, *FullPath))
		{
			return false;
		}
		int32 Start = 0;
		// Skip a UTF-8 byte-order mark (EF BB BF) if an editor added one.
		if (Bytes.Num() >= 3 && Bytes[0] == 0xEF && Bytes[1] == 0xBB && Bytes[2] == 0xBF)
		{
			Start = 3;
		}
		const int32 Count = Bytes.Num() - Start;
		if (Count <= 0)
		{
			return true;   // an empty file is still a file
		}
		// FUTF8ToTCHAR converts multi-byte UTF-8 (Turkish letters) to the engine's TCHAR text.
		const ANSICHAR* Utf8 = reinterpret_cast<const ANSICHAR*>(Bytes.GetData() + Start);
		FUTF8ToTCHAR Converter(Utf8, Count);
		OutText = FString(Converter.Length(), Converter.Get());
		return true;
	}

	bool LoadJsonObject(const FString& FullPath, TSharedPtr<FJsonObject>& OutObject, FString& OutError)
	{
		OutObject.Reset();
		OutError = FString();
		if (!FPaths::FileExists(FullPath))
		{
			OutError = TEXT("missing");
			return false;
		}
		FString Text;
		if (!ReadUtf8File(FullPath, Text))
		{
			OutError = TEXT("could not be read");
			return false;
		}
		TSharedRef<TJsonReader<TCHAR>> Reader = TJsonReaderFactory<TCHAR>::Create(Text);
		TSharedPtr<FJsonObject> Parsed;
		// Two-argument form: present in every engine version we target (newer versions only
		// add an optional third "flags" argument). A parse error returns false -> fallback.
		if (!FJsonSerializer::Deserialize(Reader, Parsed) || !Parsed.IsValid())
		{
			OutError = TEXT("not valid JSON");
			return false;
		}
		OutObject = Parsed;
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

	float GetNumber(const TSharedPtr<FJsonObject>& Obj, const TCHAR* Field, float Default)
	{
		double Value = 0.0;
		if (Obj.IsValid() && Obj->TryGetNumberField(Field, Value))
		{
			return static_cast<float>(Value);
		}
		return Default;
	}

	FString GetString(const TSharedPtr<FJsonObject>& Obj, const TCHAR* Field, const FString& Default)
	{
		FString Value;
		if (Obj.IsValid() && Obj->TryGetStringField(Field, Value))
		{
			return Value;
		}
		return Default;
	}

	bool GetBool(const TSharedPtr<FJsonObject>& Obj, const TCHAR* Field, bool Default)
	{
		bool Value = false;
		if (Obj.IsValid() && Obj->TryGetBoolField(Field, Value))
		{
			return Value;
		}
		return Default;
	}

	bool GetVec3(const TSharedPtr<FJsonObject>& Obj, const TCHAR* Field, FSunturnVecS& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (!Obj.IsValid() || !Obj->TryGetArrayField(Field, Values) || Values == nullptr || Values->Num() < 3)
		{
			return false;
		}
		double Components[3] = {0.0, 0.0, 0.0};
		for (int32 Index = 0; Index < 3; ++Index)
		{
			const TSharedPtr<FJsonValue>& Item = (*Values)[Index];
			if (!Item.IsValid() || !Item->TryGetNumber(Components[Index]))
			{
				return false;
			}
		}
		Out = FSunturnVecS(static_cast<float>(Components[0]), static_cast<float>(Components[1]),
			static_cast<float>(Components[2]));
		return true;
	}

	void GetStringArray(const TSharedPtr<FJsonObject>& Obj, const TCHAR* Field, TArray<FString>& Out)
	{
		Out.Reset();
		const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
		if (!Obj.IsValid() || !Obj->TryGetArrayField(Field, Values) || Values == nullptr)
		{
			return;
		}
		for (const TSharedPtr<FJsonValue>& Item : *Values)
		{
			FString Text;
			if (Item.IsValid() && Item->TryGetString(Text))
			{
				Out.Add(Text);
			}
		}
	}
}

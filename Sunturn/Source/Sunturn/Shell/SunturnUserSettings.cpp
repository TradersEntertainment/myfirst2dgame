// SunturnUserSettings.cpp - see SunturnUserSettings.h.
#include "Shell/SunturnUserSettings.h"

#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

#include "Shell/SunturnFiles.h"

void FSunturnUserSettings::Sanitize()
{
	auto Pct = [](int32 V)
	{
		return FMath::Clamp((V / 10) * 10, 0, 100);
	};
	MasterPct = Pct(MasterPct);
	MusicPct = Pct(MusicPct);
	EffectsPct = Pct(EffectsPct);
	WindowMode = FMath::Clamp(WindowMode, 0, 2);
	Quality = FMath::Clamp(Quality, 0, 2);
	Language = (Language == 1) ? 1 : 0;
}

FString FSunturnUserSettings::FilePath()
{
	return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("SunturnSettings.json"));
}

bool FSunturnUserSettings::Load()
{
	const FString Path = FilePath();
	if (!FPaths::FileExists(Path))
	{
		return false;
	}
	st::json::Value Root;
	FString Error;
	if (!SunturnFiles::LoadJsonFile(Path, Root, Error) || !Root.is_object())
	{
		return false;
	}
	MasterPct = FMath::RoundToInt(SunturnFiles::GetNumber(&Root, "master", float(MasterPct)));
	MusicPct = FMath::RoundToInt(SunturnFiles::GetNumber(&Root, "music", float(MusicPct)));
	EffectsPct = FMath::RoundToInt(SunturnFiles::GetNumber(&Root, "effects", float(EffectsPct)));
	WindowMode = FMath::RoundToInt(SunturnFiles::GetNumber(&Root, "window_mode", float(WindowMode)));
	Quality = FMath::RoundToInt(SunturnFiles::GetNumber(&Root, "quality", float(Quality)));
	Language = FMath::RoundToInt(SunturnFiles::GetNumber(&Root, "language", float(Language)));
	Sanitize();
	return true;
}

bool FSunturnUserSettings::Save() const
{
	FSunturnUserSettings S = *this;
	S.Sanitize();
	const FString Json = FString::Printf(
		TEXT("{\n  \"master\": %d,\n  \"music\": %d,\n  \"effects\": %d,\n  \"window_mode\": %d,\n  \"quality\": %d,\n  \"language\": %d\n}\n"),
		S.MasterPct, S.MusicPct, S.EffectsPct, S.WindowMode, S.Quality, S.Language);
	const FString Path = FilePath();
	const FString TempPath = Path + TEXT(".tmp");
	if (!FFileHelper::SaveStringToFile(Json, *TempPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		return false;
	}
	return IFileManager::Get().Move(*Path, *TempPath, true, true);
}

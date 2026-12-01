// SunturnUserSettings.h - the player's settings (the AYARLAR screen), kept in Saved/SunturnSettings.json.
//
// Saved next to SunturnProgress.json: <project>/Saved in the editor, %LOCALAPPDATA%/Sunturn/Saved in the
// packaged game. Written through a temporary file and a move, so a crash never leaves half a file.
#pragma once

#include "CoreMinimal.h"

struct FSunturnUserSettings
{
	int32 MasterPct = 100;     // 0..100 in steps of 10
	int32 MusicPct = 70;
	int32 EffectsPct = 100;    // sound effects and the ambience beds
	int32 WindowMode = 0;      // 0 = full screen, 1 = borderless window, 2 = window 1600 x 900
	int32 Quality = 0;         // 0 = Epic + Lumen, 1 = High + Lumen, 2 = Medium (Lumen off)
	int32 Language = 0;        // 0 = Turkish, 1 = English

	void Sanitize();

	static FString FilePath();

	// True when the file was there and read (a missing field keeps its default); false: the defaults.
	bool Load();

	// False when the file could not be written.
	bool Save() const;
};

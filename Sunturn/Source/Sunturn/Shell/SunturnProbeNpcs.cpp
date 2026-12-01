// SunturnProbeNpcs.cpp - one townsperson per chapter (generated pieces pk_npc_<cc>, SourceAssets/meshes/tripo_npcs).
//
// Each stands at the back edge of the walkway, breathes, and has a soft warm fill light. When Lale comes close a
// small "[E] Talk" pill appears over the person; E (or Enter / Space) opens a quiet two-language talk at the bottom of
// the screen, one line at a time, Esc closes it. Once the chapter has woken (its lamps lit) the lines change. While
// the talk is open the lab steps with idle input, like behind a menu. Nothing here changes the lab's step or a replay.
// The integration (2026-12-01): who stands where and what they say is the chapter's data ("townsperson"), and in a combat
// chapter the lab decides what E does (the talk opens from its report; its pill is the lab's prompt).
#include "Shell/SunturnProbe.h"

#include "CoreMinimal.h"

#include "Shell/SunturnAssetLibrary.h"
#include "Shell/SunturnFiles.h"
#include "Shell/SunturnLoc.h"

namespace
{
	// The townsperson is the chapter's data since the integration (probe "townsperson": stdemo::PlayTownsperson, the same
	// numbers and words the v1.0 table here held; the director: the shell reads them from FeelLab::strip().play).
	FString NpcText(const st::Bilingual& Line)
	{
		return SunturnFiles::Utf8ToString((SunturnLoc::IsEnglish() && !Line.en.empty()) ? Line.en : Line.tr);
	}

	const int32 NpcDynamicId = 782;       // after Lokum (780) and the cat (781)
	const int32 NpcLightId = 5197;        // after Lokum's candle (5194)

	// UI helpers (the same commands as SunturnProbeDemo.cpp's, which are local to that file).
	void NpcUiText(TArray<FSunturnUiCmd>& Ui, const FString& Text, float X, float Y, ESunturnFont Font, float SizePx,
		FColor Color, ESunturnAlign Align)
	{
		FSunturnUiCmd Cmd;
		Cmd.Kind = ESunturnUiKind::Text;
		Cmd.Text = Text;
		Cmd.X = X;
		Cmd.Y = Y;
		Cmd.Font = Font;
		Cmd.SizePx = SizePx;
		Cmd.Color = Color;
		Cmd.Align = Align;
		Ui.Add(Cmd);
	}

	void NpcRoundRect(TArray<FSunturnUiCmd>& Ui, float X, float Y, float W, float H, float Radius, FColor Color)
	{
		FSunturnUiCmd Cmd;
		Cmd.Kind = ESunturnUiKind::RoundRect;
		Cmd.X = X;
		Cmd.Y = Y;
		Cmd.W = W;
		Cmd.H = H;
		Cmd.Radius = Radius;
		Cmd.Color = Color;
		Ui.Add(Cmd);
	}

	void NpcLine(TArray<FSunturnUiCmd>& Ui, float X, float Y, float X2, float Y2, float Thickness, FColor Color)
	{
		FSunturnUiCmd Cmd;
		Cmd.Kind = ESunturnUiKind::Line;
		Cmd.X = X;
		Cmd.Y = Y;
		Cmd.X2 = X2;
		Cmd.Y2 = Y2;
		Cmd.Thickness = Thickness;
		Cmd.Color = Color;
		Ui.Add(Cmd);
	}

	// Splits a line at a space into at most two parts of about MaxChars characters (the HUD does not wrap).
	void SplitLine(const FString& Text, int32 MaxChars, FString& OutA, FString& OutB)
	{
		if (Text.Len() <= MaxChars)
		{
			OutA = Text;
			OutB.Reset();
			return;
		}
		int32 Cut = MaxChars;
		while (Cut > MaxChars / 2 && Text[Cut] != TEXT(' '))
		{
			--Cut;
		}
		OutA = Text.Left(Cut);
		OutB = Text.Mid(Cut + 1);
	}
}

void FSunturnProbe::SetupFeelNpc()
{
	const stdemo::PlayTownsperson& Person = FeelLab.strip().play.townsperson;
	FeelNpcX = Person.x;
	FeelNpcY = -0.46f;
	bFeelNpcPlaced = Person.present && SampleFeelGroundY(FeelNpcX, FeelNpcY);
	FeelNpcYaw = 0.0f;
	bNpcTalkOpen = false;
	NpcTalkLine = 0;
	NpcTalkCooldown = 0.0f;
	NpcBreathPhase = float(FeelChapter) * 1.3f;
}

bool FSunturnProbe::IsNpcNear() const
{
	if (!bFeelNpcMesh || !bFeelNpcPlaced || FeelDepthLayer != 0 || FeelUiMode != 0)
	{
		return false;
	}
	return FMath::Abs(FeelLab.body().pos.x - FeelNpcX) <= FeelLab.strip().play.townsperson.talk_range;
}

int32 FSunturnProbe::NpcLineCount() const
{
	const stdemo::PlayTownsperson& Person = FeelLab.strip().play.townsperson;
	return static_cast<int32>(bNpcTalkAfter ? Person.after.size() : Person.before.size());
}

bool FSunturnProbe::UpdateFeelNpcTalk(const FSunturnInput& Input)
{
	// Called by the menu state machine while playing (FeelUiMode 0). True when it used this frame's input.
	if (bNpcTalkOpen)
	{
		const bool bAdvance = Input.bDioramaPressed || Input.bConfirmPressed || Input.bJumpPressed;
		if (Input.bMenuEscapePressed || Input.bPadBackPressed)
		{
			bNpcTalkOpen = false;
			NpcTalkCooldown = 0.45f;
			AddFeelUiCue(TEXT("ui_back"), 0.5f);
		}
		else if (bAdvance)
		{
			if (NpcTalkLine + 1 < NpcLineCount())
			{
				++NpcTalkLine;
				AddFeelUiCue(TEXT("sfx_cmn_page_turn"), 0.42f, 1.05f);
			}
			else
			{
				bNpcTalkOpen = false;
				NpcTalkCooldown = 0.45f;
				AddFeelUiCue(TEXT("sfx_cmn_page_turn"), 0.38f, 0.92f);
			}
		}
		return true;
	}
	// In a combat chapter the lab decides what E does (nearest first, one meaning: stdemo::LabPlay); the talk opens from
	// its report (SunturnProbeCombat.cpp UpdateFeelCombat).
	if (!IsFeelCombat() && NpcTalkCooldown <= 0.0f && Input.bDioramaPressed && IsNpcNear())
	{
		bNpcTalkOpen = true;
		NpcTalkLine = 0;
		bNpcTalkAfter = (CompletedChaptersMask & (1u << uint32(FMath::Clamp(FeelChapter, 1, 5) - 1))) != 0u;
		AddFeelUiCue(TEXT("sfx_cmn_page_turn"), 0.45f, 1.0f);
		return true;
	}
	return false;
}

void FSunturnProbe::UpdateFeelNpc(float Dt)
{
	if (bForcedNpcTalk && bFeelNpcMesh && bFeelNpcPlaced && FeelUiMode == 0 && !bNpcTalkOpen && !bFinaleActive)
	{
		// -SunturnNpcTalk (non-shipping still): the talk open on its first line
		bForcedNpcTalk = false;
		bNpcTalkOpen = true;
		NpcTalkLine = 0;
		bNpcTalkAfter = (CompletedChaptersMask & (1u << uint32(FMath::Clamp(FeelChapter, 1, 5) - 1))) != 0u;
	}
	NpcTalkCooldown = FMath::Max(0.0f, NpcTalkCooldown - Dt);
	NpcBreathPhase += Dt * 1.15f;
	NpcTalkBox = FMath::FInterpTo(NpcTalkBox, bNpcTalkOpen ? 1.0f : 0.0f, Dt, 9.0f);
	// a small turn toward her while she is close
	const float Toward = FMath::Clamp((FeelLab.body().pos.x - FeelNpcX) * 9.0f, -24.0f, 24.0f);
	const bool bClose = FMath::Abs(FeelLab.body().pos.x - FeelNpcX) < 5.0f && FeelDepthLayer == 0;
	FeelNpcYaw = FMath::FInterpTo(FeelNpcYaw, bClose ? Toward : 0.0f, Dt, 2.2f);
}

void FSunturnProbe::DrawFeelNpc(FSunturnFrame& Out)
{
	if (!bFeelNpcMesh || !bFeelNpcPlaced)
	{
		return;
	}
	const stdemo::PlayTownsperson& Person = FeelLab.strip().play.townsperson;
	const float Breath = 0.007f * FMath::Sin(NpcBreathPhase * 2.0f * PI / 4.2f);
	FSunturnDynamicState Npc;
	Npc.Id = NpcDynamicId;
	Npc.AssetId = SunturnFiles::Utf8ToString(Person.asset);
	Npc.Xform.Pos = FSunturnVecS(FeelNpcX, FeelNpcY, Person.z);
	Npc.Xform.Rot = MakeRotation(FeelNpcYaw, 0.0f, 0.0f);
	Npc.Xform.Scale = FSunturnVecS(1.0f, 1.0f + Breath, 1.0f);   // the origin is between the feet
	Npc.bCastShadows = true;
	Out.Dynamics.Add(Npc);

	const bool bNear = IsNpcNear() || bNpcTalkOpen;
	FSunturnLightState Fill;
	Fill.Id = NpcLightId;
	Fill.Pos = FSunturnVecS(FeelNpcX - 0.35f, FeelNpcY + 1.55f, Person.z - 1.1f);
	Fill.Color = FLinearColor(1.0f, 0.80f, 0.58f);
	Fill.IntensityCd = bNear ? 7.5f : 4.5f;
	Fill.RadiusM = 3.4f;
	Fill.SourceRadiusM = 0.6f;
	Fill.bShadows = false;
	Out.Lights.Add(Fill);
}

void FSunturnProbe::BuildFeelNpcUi(TArray<FSunturnUiCmd>& Ui) const
{
	if (!bFeelNpcMesh || !bFeelNpcPlaced)
	{
		return;
	}
	const stdemo::PlayTownsperson& Person = FeelLab.strip().play.townsperson;
	const FString Name = NpcText(Person.name);
	// the "[E] Talk" pill (a combat chapter's E pill is the lab's prompt: SunturnProbeCombat.cpp)
	if (!bNpcTalkOpen && IsNpcNear() && !IsFeelCombat())
	{
		float Sx = 0.0f;
		float Sy = 0.0f;
		if (FeelLab.project(st::Vec3{FeelNpcX, FeelNpcY + 2.05f, Person.z}, Sx, Sy) && Sx > 120.0f && Sx < 1800.0f && Sy > 100.0f)
		{
			const FString Badge = FString::Printf(TEXT("[E]  %s  \u00B7  %s"), SunturnLoc::Tx(TEXT("Konu\u015F"), TEXT("Talk")), *Name);
			const float W = FMath::Clamp(float(Badge.Len()) * 9.5f + 40.0f, 220.0f, 560.0f);
			NpcRoundRect(Ui, Sx - 0.5f * W, Sy - 20.0f, W, 36.0f, 13.0f, FColor(22, 18, 16, 214));
			NpcUiText(Ui, Badge, Sx, Sy - 12.0f, ESunturnFont::Ui, 17.0f, FColor(255, 228, 146, 255), ESunturnAlign::Center);
		}
	}
	if (NpcTalkBox < 0.02f)
	{
		return;
	}
	// the talk: a dark band low on the screen, the name in brass, the line in the hand font
	const float A = FMath::Clamp(NpcTalkBox, 0.0f, 1.0f);
	const float Bx = 330.0f;
	const float Bw = 1260.0f;
	const float By = 806.0f + (1.0f - A) * 24.0f;
	const float Bh = 196.0f;
	NpcRoundRect(Ui, Bx, By, Bw, Bh, 22.0f, FColor(14, 12, 18, uint8(222.0f * A)));
	NpcLine(Ui, Bx + 40.0f, By + 56.0f, Bx + Bw - 40.0f, By + 56.0f, 1.4f, FColor(228, 190, 114, uint8(150.0f * A)));
	NpcUiText(Ui, Name, Bx + 44.0f, By + 16.0f, ESunturnFont::Title, 25.0f, FColor(236, 196, 118, uint8(255.0f * A)), ESunturnAlign::Left);
	const int32 Count = NpcLineCount();
	if (Count <= 0)
	{
		return;
	}
	const int32 Index = FMath::Clamp(NpcTalkLine, 0, Count - 1);
	const st::Bilingual& Line = bNpcTalkAfter ? Person.after[static_cast<std::size_t>(Index)] : Person.before[static_cast<std::size_t>(Index)];
	FString First;
	FString Second;
	SplitLine(NpcText(Line), 74, First, Second);
	NpcUiText(Ui, First, Bx + 44.0f, By + 74.0f, ESunturnFont::Hand, 29.0f, FColor(250, 240, 220, uint8(255.0f * A)), ESunturnAlign::Left);
	if (!Second.IsEmpty())
	{
		NpcUiText(Ui, Second, Bx + 44.0f, By + 112.0f, ESunturnFont::Hand, 29.0f, FColor(250, 240, 220, uint8(255.0f * A)), ESunturnAlign::Left);
	}
	const FString Footer = FString::Printf(TEXT("%d / %d   \u00B7   %s"), Index + 1, Count,
		SunturnLoc::Tx(TEXT("E / Enter  Devam   \u00B7   Esc  Kapat"), TEXT("E / Enter  Continue   \u00B7   Esc  Close")));
	NpcUiText(Ui, Footer, Bx + Bw - 44.0f, By + Bh - 38.0f, ESunturnFont::Ui, 15.0f, FColor(218, 204, 180, uint8(200.0f * A)), ESunturnAlign::Right);
}

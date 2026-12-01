// SunturnProbeNpcs.cpp - one townsperson per chapter (generated pieces pk_npc_<cc>, SourceAssets/meshes/tripo_npcs).
//
// Each stands at the back edge of the walkway, breathes, and has a soft warm fill light. When Lale comes close a
// small "[E] Talk" pill appears over the person; E (or Enter / Space) opens a quiet two-language talk at the bottom of
// the screen, one line at a time, Esc closes it. Once the chapter has woken (its lamps lit) the lines change. While
// the talk is open the lab steps with idle input, like behind a menu. Nothing here changes the lab's step or a replay.
#include "Shell/SunturnProbe.h"

#include "CoreMinimal.h"

#include "Shell/SunturnAssetLibrary.h"
#include "Shell/SunturnLoc.h"

namespace
{
	struct FNpcLine
	{
		const TCHAR* Tr;
		const TCHAR* En;
	};

	struct FNpcDef
	{
		const TCHAR* AssetId;
		float X;                 // on the walkway, metres (clear of the posts, more than 4.1 m from a diorama)
		const TCHAR* NameTr;
		const TCHAR* NameEn;
		FNpcLine Before[3];
		FNpcLine After[2];
	};

	// Chapter I..V. The lines are short on purpose: the box does not wrap a line longer than about 86 characters.
	const FNpcDef NpcDefs[5] = {
		{ TEXT("pk_npc_ege"), 61.6f,
			TEXT("Rahmi Usta \u00B7 F\u0131r\u0131nc\u0131"), TEXT("Rahmi Usta \u00B7 the baker"),
			{
				{ TEXT("Hamur acele sevmez, k\u0131z\u0131m. Saat de \u00F6yleydi."),
				  TEXT("Dough doesn\u2019t like to be hurried, my girl. Neither did the clock.") },
				{ TEXT("Kule be\u015Fi on yedi ge\u00E7e durdu. \u0130lk ekmek o s\u0131rada f\u0131r\u0131ndan yeni \u00E7\u0131km\u0131\u015Ft\u0131."),
				  TEXT("The tower stopped at seventeen past five. The first loaves had just come out.") },
				{ TEXT("Deden her sabah o saatte u\u011Frard\u0131. Fenerini h\u00E2l\u00E2 ben doldururum."),
				  TEXT("Your grandfather came by at that hour every morning. I still fill his lantern.") },
			},
			{
				{ TEXT("Kulenin g\u00F6lgesi yine kay\u0131yor. Hamur da kabard\u0131, bak."),
				  TEXT("The tower\u2019s shadow is moving again. And look, the dough has risen.") },
				{ TEXT("Sabri Efendi g\u00F6rseydi bir \u015Fey demezdi. \u00C7ay\u0131n\u0131 koyard\u0131, o kadar."),
				  TEXT("Sabri Efendi wouldn\u2019t have said a word. He\u2019d have poured your tea, that\u2019s all.") },
			} },
		{ TEXT("pk_npc_kap"), 52.6f,
			TEXT("H\u0131d\u0131r \u00B7 Baloncu"), TEXT("H\u0131d\u0131r \u00B7 the balloon maker"),
			{
				{ TEXT("R\u00FCzg\u00E2r dinmeden balon kalkmaz. \u00DC\u00E7 sabah bekledik, deden ve ben."),
				  TEXT("A balloon won\u2019t rise until the wind drops. We waited three mornings, he and I.") },
				{ TEXT("K\u0131rk alt\u0131n\u0131n \u015Fafa\u011F\u0131yd\u0131. Annemin \u00E7ar\u015Faflar\u0131ndan on dokuz yama diktim."),
				  TEXT("The dawn of forty-six. I sewed nineteen patches from my mother\u2019s sheets.") },
				{ TEXT("\u201CBir sabah d\u00F6nerim\u201D dedi. Eldivenleri h\u00E2l\u00E2 belimde, hi\u00E7 giyilmedi."),
				  TEXT("\u201CI\u2019ll come back some morning,\u201D he said. The gloves are still at my belt, never worn.") },
			},
			{
				{ TEXT("Vadinin \u00FCst\u00FCnde \u0131\u015F\u0131k var. Sabah sonunda geldi, ge\u00E7 de olsa."),
				  TEXT("There is light over the valley. The morning came at last, however late.") },
				{ TEXT("Eldivenleri sen al. Onun elleri senin ellerine benzerdi."),
				  TEXT("Take the gloves. His hands were like yours.") },
			} },
		{ TEXT("pk_npc_jpn"), 55.4f,
			TEXT("Sh\u014Dkei \u00B7 Rahibe"), TEXT("Sh\u014Dkei \u00B7 the nun"),
			{
				{ TEXT("\u00C7an be\u015F dakika erken \u00E7alar. Ay pencereye varmadan."),
				  TEXT("The bell rings five minutes early. Before the moon reaches the window.") },
				{ TEXT("Deden \u201Cgelecek k\u0131\u015F d\u00FCzeltirim\u201D dedi. K\u0131rk k\u0131\u015F ge\u00E7ti."),
				  TEXT("Your grandfather said he would fix it next winter. Forty winters have gone.") },
				{ TEXT("Ben hi\u00E7 d\u00FCzeltmedim. Be\u015F dakika bana yetti."),
				  TEXT("I never fixed it. Five minutes were enough for me.") },
			},
			{
				{ TEXT("Ay pencerede, \u00E7an susuyor. Tam vaktinde."),
				  TEXT("The moon is in the window and the bell is quiet. Right on time.") },
				{ TEXT("Ona s\u00F6yle\u2026 yok, s\u00F6yleme. O zaten bilirdi."),
				  TEXT("Tell him\u2026 no, don\u2019t. He always knew.") },
			} },
		{ TEXT("pk_npc_prg"), 55.0f,
			TEXT("Marenka \u00B7 Kom\u015Fu"), TEXT("Marenka \u00B7 the neighbour"),
			{
				{ TEXT("Bir k\u0131\u015F boyunca d\u00F6rd\u00FCm\u00FCz ayn\u0131 masada oturduk. Deden be\u015Finciydi."),
				  TEXT("For one winter the four of us sat at the same table. Your grandfather made five.") },
				{ TEXT("\u201CBaharda gelirim\u201D dedi. D\u00FC\u011F\u00FCne yeti\u015Fecekti."),
				  TEXT("\u201CI\u2019ll come in the spring,\u201D he said. He meant to be at the wedding.") },
				{ TEXT("Fincan\u0131n\u0131 h\u00E2l\u00E2 saklar\u0131m. Kimse i\u00E7inden i\u00E7medi."),
				  TEXT("I still keep his cup. No one has drunk from it.") },
			},
			{
				{ TEXT("Eski saat yine do\u011Fru vuruyor. D\u00F6rd\u00FCm\u00FCz de duyduk."),
				  TEXT("The old clock strikes true again. All four of us heard it.") },
				{ TEXT("Fincan\u0131 dolduray\u0131m m\u0131? Bu sefer biri i\u00E7sin."),
				  TEXT("Shall I fill the cup? This time someone should drink.") },
			} },
		{ TEXT("pk_npc_kzy"), 55.0f,
			TEXT("Signe \u00B7 Fenerci"), TEXT("Signe \u00B7 the lightkeeper"),
			{
				{ TEXT("Her ak\u015Fam sekizde fenerimi yakar\u0131m. Masaya iki tabak koyar\u0131m."),
				  TEXT("Every evening at eight I light my lantern. I set two plates.") },
				{ TEXT("Deden merce\u011Fi bana b\u0131rakt\u0131. K\u0131rk y\u0131ld\u0131r bu odada."),
				  TEXT("Your grandfather left the lens with me. Forty years it has been in this room.") },
				{ TEXT("O gece fener d\u00F6nmedi. Kimse bir \u015Fey s\u00F6ylemedi. Ben de."),
				  TEXT("That night the light didn\u2019t turn. No one said anything. Nor did I.") },
			},
			{
				{ TEXT("I\u015F\u0131k yine d\u00F6n\u00FCyor. Fiyordun \u00F6b\u00FCr ucuna kadar."),
				  TEXT("The light is turning again. All the way across the fjord.") },
				{ TEXT("Mercek senin. Ama burada kals\u0131n, \u0131\u015F\u0131\u011F\u0131n yan\u0131nda."),
				  TEXT("The lens is yours. But let it stay here, by the light.") },
			} },
	};

	const FNpcDef& NpcDefFor(int32 Chapter)
	{
		return NpcDefs[FMath::Clamp(Chapter, 1, 5) - 1];
	}

	const float NpcDepthZ = 0.85f;        // the back edge of the walkway (the cat sits at 0.84)
	const float NpcTalkRange = 2.2f;      // metres between Lale and the person for "[E] Talk"
	const int32 NpcDynamicId = 782;       // after Lokum (780) and the cat (781)
	const int32 NpcLightId = 5197;        // after Lokum's candle (5194)

	// UI helpers (the same commands as SunturnProbeDemo.cpp's, which are local to that file).
	void NpcText(TArray<FSunturnUiCmd>& Ui, const FString& Text, float X, float Y, ESunturnFont Font, float SizePx,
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
	const FNpcDef& Def = NpcDefFor(FeelChapter);
	FeelNpcX = Def.X;
	FeelNpcY = -0.46f;
	bFeelNpcPlaced = SampleFeelGroundY(FeelNpcX, FeelNpcY);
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
	return FMath::Abs(FeelLab.body().pos.x - FeelNpcX) <= NpcTalkRange;
}

int32 FSunturnProbe::NpcLineCount() const
{
	return bNpcTalkAfter ? 2 : 3;
}

bool FSunturnProbe::UpdateFeelNpcTalk(const FSunturnInput& Input)
{
	// Called by the menu state machine while playing (FeelUiMode 0). True when it used this frame's input.
	if (bNpcTalkOpen)
	{
		const bool bAdvance = Input.bDioramaPressed || Input.bConfirmPressed || Input.bJumpPressed;
		if (Input.bMenuEscapePressed)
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
				AddFeelUiCue(TEXT("ui_page_turn"), 0.42f, 1.05f);
			}
			else
			{
				bNpcTalkOpen = false;
				NpcTalkCooldown = 0.45f;
				AddFeelUiCue(TEXT("ui_page_turn"), 0.38f, 0.92f);
			}
		}
		return true;
	}
	if (NpcTalkCooldown <= 0.0f && Input.bDioramaPressed && IsNpcNear())
	{
		bNpcTalkOpen = true;
		NpcTalkLine = 0;
		bNpcTalkAfter = (CompletedChaptersMask & (1u << uint32(FMath::Clamp(FeelChapter, 1, 5) - 1))) != 0u;
		AddFeelUiCue(TEXT("ui_page_turn"), 0.45f, 1.0f);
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
	const FNpcDef& Def = NpcDefFor(FeelChapter);
	const float Breath = 0.007f * FMath::Sin(NpcBreathPhase * 2.0f * PI / 4.2f);
	FSunturnDynamicState Npc;
	Npc.Id = NpcDynamicId;
	Npc.AssetId = Def.AssetId;
	Npc.Xform.Pos = FSunturnVecS(FeelNpcX, FeelNpcY, NpcDepthZ);
	Npc.Xform.Rot = MakeRotation(FeelNpcYaw, 0.0f, 0.0f);
	Npc.Xform.Scale = FSunturnVecS(1.0f, 1.0f + Breath, 1.0f);   // the origin is between the feet
	Npc.bCastShadows = true;
	Out.Dynamics.Add(Npc);

	const bool bNear = IsNpcNear() || bNpcTalkOpen;
	FSunturnLightState Fill;
	Fill.Id = NpcLightId;
	Fill.Pos = FSunturnVecS(FeelNpcX - 0.35f, FeelNpcY + 1.55f, NpcDepthZ - 1.1f);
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
	const FNpcDef& Def = NpcDefFor(FeelChapter);
	const FString Name = SunturnLoc::Tx(Def.NameTr, Def.NameEn);
	if (!bNpcTalkOpen && IsNpcNear())
	{
		float Sx = 0.0f;
		float Sy = 0.0f;
		if (FeelLab.project(st::Vec3{FeelNpcX, FeelNpcY + 2.05f, NpcDepthZ}, Sx, Sy) && Sx > 120.0f && Sx < 1800.0f && Sy > 100.0f)
		{
			const FString Badge = FString::Printf(TEXT("[E]  %s  \u00B7  %s"), SunturnLoc::Tx(TEXT("Konu\u015F"), TEXT("Talk")), *Name);
			const float W = FMath::Clamp(float(Badge.Len()) * 9.5f + 40.0f, 220.0f, 560.0f);
			NpcRoundRect(Ui, Sx - 0.5f * W, Sy - 20.0f, W, 36.0f, 13.0f, FColor(22, 18, 16, 214));
			NpcText(Ui, Badge, Sx, Sy - 12.0f, ESunturnFont::Ui, 17.0f, FColor(255, 228, 146, 255), ESunturnAlign::Center);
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
	NpcText(Ui, Name, Bx + 44.0f, By + 16.0f, ESunturnFont::Title, 25.0f, FColor(236, 196, 118, uint8(255.0f * A)), ESunturnAlign::Left);
	const int32 Count = NpcLineCount();
	const int32 Index = FMath::Clamp(NpcTalkLine, 0, Count - 1);
	const FNpcLine& Line = bNpcTalkAfter ? Def.After[Index] : Def.Before[Index];
	FString First;
	FString Second;
	SplitLine(SunturnLoc::Tx(Line.Tr, Line.En), 74, First, Second);
	NpcText(Ui, First, Bx + 44.0f, By + 74.0f, ESunturnFont::Hand, 29.0f, FColor(250, 240, 220, uint8(255.0f * A)), ESunturnAlign::Left);
	if (!Second.IsEmpty())
	{
		NpcText(Ui, Second, Bx + 44.0f, By + 112.0f, ESunturnFont::Hand, 29.0f, FColor(250, 240, 220, uint8(255.0f * A)), ESunturnAlign::Left);
	}
	const FString Footer = FString::Printf(TEXT("%d / %d   \u00B7   %s"), Index + 1, Count,
		SunturnLoc::Tx(TEXT("E / Enter  Devam   \u00B7   Esc  Kapat"), TEXT("E / Enter  Continue   \u00B7   Esc  Close")));
	NpcText(Ui, Footer, Bx + Bw - 44.0f, By + Bh - 38.0f, ESunturnFont::Ui, 15.0f, FColor(218, 204, 180, uint8(200.0f * A)), ESunturnAlign::Right);
}

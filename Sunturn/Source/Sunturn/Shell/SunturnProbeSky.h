// SunturnProbeSky.h - the probe's built-in 24-hour mood table (TEMPORARY, like the probe).
//
// Later the portable core computes FrameView.sky from each chapter's mood keys. Until then this
// small table produces a believable day so the sky rig can be checked on the owner's PC:
// dawn, morning, noon, golden hour, dusk, blue hour, night - interpolated with a monotone
// cubic (no overshoot, no pops while the hour turns), values per TECH_SPEC 7
// (sun 10 lux at noon, ~4 at golden hour, 0 at blue hour; moon 0.15..0.3 lux).
#pragma once

#include "CoreMinimal.h"

#include "Shell/SunturnFrame.h"

namespace SunturnProbeSky
{
	// Fills every field of OutSky for the given hour [0, 24). OutLamp (0..1) says how much the
	// practical lights (lanterns) should be on at that hour; OutDaylight (0..1) how much it is day.
	void Evaluate(float Hour, FSunturnSkyState& OutSky, float& OutLamp, float& OutDaylight);

	// English name of the mood whose key is closest before the hour, e.g. "golden hour"
	// (F1 overlay / diagnostics only).
	const TCHAR* MoodName(float Hour);

	// The same mood in Turkish, lower case, e.g. "alt\u0131n saat" (shown on the clock dial).
	const TCHAR* MoodNameTr(float Hour);
}

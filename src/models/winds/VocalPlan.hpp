// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/winds/VocalConstants.hpp"
#include "models/speech/SpeechManner.hpp"
#include "models/winds/PitchLine.hpp"
#include "models/winds/VoiceFlesh.hpp"

namespace instrument
{
	struct VocalPlan
	{
		vocal::Style style = vocal::Choir;
		vocal::Throat throat = vocal::ClearThroat;
		double weight = 1.0; // per singer, for incoherent power addition
		double leak = 0.0; // m^2, left open behind a man's folds
		double folds = 1.0; // their size, over the singer's own
		double fade = vocal::USUAL_FADE; // s, for the voice to die away
		double belly = 0.0; // 0 to 1, how hard it pushes as a note begins
		bool wheelBlows = false; // the modulation wheel pushes the breath, instead of bending the note to and fro
		bool wheelStirs = false; // or it stirs the singer
		double feeling = 0.35;	 // 0 to 1, from calm to fury: see Feeling
		double phrasing = 0.0;	 // 0 to 1, how much they shape the line by themselves: see Phrasing
		PitchLine line;
		SpeechManner manner;
		VoiceFlesh flesh;
	};
}

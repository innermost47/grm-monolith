// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "models/bodies/BodyModuleParams.hpp"
#include "models/bodies/NoteMap.hpp"

namespace instrument
{
	// The maker of a reed instrument, who cuts the pipe by playing it: a reed is late, and drags the note under the resonance of its pipe by
	// more or less, as it is close to its own. Each note is blown for a moment in a pipe made of two waves, and what it sounds is kept.
	class ReedTuner
	{
	public:
		// How far each note sounds from the resonance of its pipe (BodyScale::pull). Never on the audio thread.
		static void tune(const BodyModuleParams &params, NoteMap &map);

	private:
		static constexpr int LOWEST = 21, STEP = 3, TRIED = 28; // notes, from the first of a piano to past the last of an oboe
		using Pulls = std::array<double, TRIED>;
		static double cut(const BodyModuleParams &params, double hz); // the pull of the pipe that sounds that note, semitones
		static double blown(const BodyModuleParams &params, double hz, double pull); // what a pipe cut for that pull does, the lips held for hz
		static Pulls of(const BodyModuleParams &params);
	};
}

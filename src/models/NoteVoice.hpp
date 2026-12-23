// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <optional>
#include "core/CoreConstants.hpp"
#include "models/LfoTarget.hpp"
#include "models/NoteFade.hpp"

namespace instrument
{
	// What a phrase does not hold and its notes depend on: where the knobs of the track stand, how its body fades, the tempo.
	struct NoteVoice
	{
		std::array<std::optional<float>, LfoRateBase> rest; // travel of each knob; none when it is not heard
		std::array<NoteFade, MIDI_KEY_COUNT> fades{};
		bool struck = false; // what plays it is done as soon as it has struck
		double secondsPerQuarter = 0.5;
		bool operator==(const NoteVoice &o) const { return rest == o.rest && fades == o.fades && struck == o.struck && secondsPerQuarter == o.secondsPerQuarter; }
	};
}

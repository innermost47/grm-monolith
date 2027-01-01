// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <optional>
#include "models/midi/Voicing.hpp"
#include "core/engine/CoreConstants.hpp"
#include "models/gestures/LfoTarget.hpp"
#include "models/rolls/NoteFade.hpp"

namespace instrument
{
	// What a phrase does not hold and its notes depend on: where the knobs of the track stand, how its body fades, the tempo.
	struct NoteVoice
	{
		std::array<std::optional<float>, LfoRateBase> rest; // travel of each knob; none when it is not heard
		std::array<NoteFade, MIDI_KEY_COUNT> fades{};
		bool struck = false; // what plays it is done as soon as it has struck
		double secondsPerQuarter = 0.5;
		Voicing mode = Voicing::Poly;
		bool pitched = true; // its keys are notes, not strokes on a head
		bool sequenced = true; // its track plays it
		bool breathes = false; // somebody blows or sings: the breaths of the phrase cut its notes
		std::array<float, OCTAVE_SEMITONES> tuned{}; // cents from equal temperament, from C: the scale of its module
		int group(int key) const
		{
			if (mode == Voicing::Mono || mode == Voicing::MonoLegato)
				return 0;
			const int slot = fades[static_cast<std::size_t>(key)].group;
			return mode == Voicing::Poly ? -1 : slot;
		}
		bool operator==(const NoteVoice &o) const { return tuned == o.tuned && mode == o.mode && rest == o.rest && fades == o.fades && struck == o.struck && pitched == o.pitched && sequenced == o.sequenced && breathes == o.breathes && secondsPerQuarter == o.secondsPerQuarter; }
	};
}

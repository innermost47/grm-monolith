// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/BodyModuleParams.hpp"
#include "models/bodies/NoteMap.hpp"

namespace instrument
{
	// Reads the note map on the audio thread: the body that sounds `frequency`, interpolated geometrically between
	// the two nearest semitones (fine pitch, pitch LFO, slides). Applied as factors on `params`, so whatever the
	// knobs and the LFO set stays in play. Never allocates.
	// `drift`: how far the knobs have gone from those the map was solved for (a hand, an LFO), as the ratio of the pitches of the
	// two bodies. Only the shape of the body follows it: the note, the key it is and the wire it has are still the same.
	class NoteScaling
	{
	public:
		static BodyModuleParams apply(const BodyModuleParams &params, const NoteMap &map, double frequency, double drift = 1.0);
		// The map entry a string set plays `frequency` on: wires are discrete, never interpolated.
		// The body once the player has bent its note by `bend` semitones: a fretted string gets tighter, a string
		// stopped without frets or a column gets shorter. A solid keeps its shape and only its pitch moves.
		static void bend(BodyModuleParams &params, const NoteMap *map, double &frequency);
		static int wireNote(double frequency);
		static double pull(const NoteMap &map, double frequency, double freed); // BodyScale::pull, in between too; `freed`: BodyModuleParams::lipsFreed
		// `params` played on `map` with the sitar pull it carries (tension and speaking length), and the
		// frequency the pulled wire sounds.
		static BodyModuleParams pulled(const BodyModuleParams &params, const NoteMap &map, double &frequency, double drift = 1.0);
	};
}

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/AbsorbentAllpass.h"
#include "core/AbsorbentDelay.h"
#include "core/AllpassDiffuser.h"
#include "core/CoreConstants.hpp"
#include "models/ModuleSignals.hpp"
#include "models/RoomConfig.hpp"

namespace instrument
{
	// Sixteen-line feedback delay network (orthogonal Hadamard feedback, diffused input, a decay all-pass in each
	// line, every delay losing per band what the room's reverberation time takes), fed by every module, and each
	// module's own direct sound: delayed by its distance, spread in 1/r, through the air. Linear: it never clips in
	// its loop.
	class RoomDSP
	{
	public:
		// Allocates the delay lines (never on the audio thread), then resets.
		void prepare(double sampleRate);
		// Silences the room without allocating (the audio thread's safety net uses it).
		void reset();
		// A room that has not sounded since its reset takes the configuration at once; one that sounds glides to it
		// (lengths, losses and distances: a source that moves is heard moving).
		void applyConfig(const RoomConfig &config);
		void process(const ModuleSignals &in, double &l, double &r);

	private:
		using LineValues = std::array<double, ROOM_LINES>;

		// Each line's output: its delayed sample through its loss, then through its decay all-pass.
		void readLines(LineValues &out);

		RoomConfig cfg;
		AbsorbentDelay lines[ROOM_LINES];
		AbsorbentAllpass decays[ROOM_LINES];
		AllpassDiffuser diffusers[ROOM_DIFFUSERS];
		AbsorbentDelay directLeft[NUM_MODULES];
		AbsorbentDelay directRight[NUM_MODULES];
		double smoothedDirectGain[NUM_MODULES] = {};
		bool prepared = false;
		bool silentSinceReset = true;
	};
}

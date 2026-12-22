// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/AbsorbentAllpass.h"
#include "core/AbsorbentDelay.h"
#include "core/AllpassDiffuser.h"
#include "core/EarlyReflections.h"
#include "core/GlidingValue.h"
#include "core/QuietGate.h"
#include "core/RoomKeyRenderer.h"
#include "core/CoreConstants.hpp"
#include "models/ModuleSignals.hpp"
#include "models/RoomConfig.hpp"

namespace instrument
{
	// What the listener hears of every module in the room: its direct sound (delayed by its distance, spread in 1/r,
	// through the air), its early reflections (image sources, EarlyReflections), then the diffuse field of a
	// sixteen-line feedback delay network (orthogonal Hadamard feedback, diffused input, a decay all-pass in each
	// line, every delay losing per band what the room's reverberation time takes). Linear: it never clips in its
	// loop. A room where nothing sounds any more costs nothing until something does.
	class RoomDSP
	{
	public:
		// Allocates the delay lines (never on the audio thread), then resets.
		void prepare(double sampleRate);
		// Silences the room without allocating (the audio thread's safety net uses it).
		void reset();
		// A room at rest takes the configuration at once and sleeps on; one that sounds glides to it
		// (lengths, losses and distances: a source that moves is heard moving).
		void applyConfig(const RoomConfig &config);
		// The same room, dry unless `heard`; its modules then leave as they are, whatever their distance.
		void applyConfig(const RoomConfig &config, bool heard);
		void process(const ModuleSignals &in, double &l, double &r);
		RoomKeyRenderer &keyRenderer() { return keys; }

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
		GlidingValue directGain[NUM_MODULES];
		GlidingValue dryGain[NUM_MODULES];
		bool dryAtDistance = true; // the dry sound keeps the level of the direct one
		double dryTarget(int module) const { return dryAtDistance ? cfg.direct_gain[module] : 1.0; }
		void configure(const RoomConfig &config, bool heard, bool atDistance);
		EarlyReflections early;
		RoomKeyRenderer keys;
		bool prepared = false;
		bool untouched = true; // nothing has sounded since its reset, not even dry
		QuietGate gate;
		// Sets every glide at the configuration: for a room in which nothing is heard any more.
		void settle();
		void renderRoom(const ModuleSignals &in, double &l, double &r);
		// Share of the room in what leaves; the rest is dry.
		void mixDry(const ModuleSignals &in, double &l, double &r);
		double presence = 1.0, switchStep = 1.0;
	};
}

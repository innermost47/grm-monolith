// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/room/absorption/AbsorbentAllpasses.h"
#include "core/room/absorption/AbsorbentDelays.h"
#include "core/room/AllpassDiffuser.h"
#include "core/room/EarlyReflections.h"
#include "core/engine/GlidingValue.h"
#include "core/engine/QuietGate.h"
#include "core/room/keys/RoomKeyRenderer.h"
#include "core/engine/CoreConstants.hpp"
#include "models/engine/SpotSignals.hpp"
#include "models/room/RoomConfig.hpp"

namespace instrument
{
	// What the listener hears of every instrument in the room: its direct sound (delayed by its distance, spread in 1/r,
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
		void move(int module, double metres, double sampleRate);
		void process(const SpotSignals &in, double &l, double &r, SpotSignals *meters = nullptr);
		RoomKeyRenderer &keyRenderer() { return keys; }
		// The spots it still listens to: what has left one goes on to the listener, though nobody stands there any more.
		int listening() const { return spots; }

	private:
		RoomConfig cfg;
		int spots = NUM_MODULES; // those that sound; one that has just been left is followed until the room is silent
		AbsorbentDelays<ROOM_LINES> lines;
		AbsorbentAllpasses<ROOM_LINES> decays;
		AllpassDiffuser diffusers[ROOM_DIFFUSERS];
		AbsorbentDelays<2 * place::SPOTS> direct; // left then right of each source
		GlidingValue directGain[place::SPOTS];
		GlidingValue diffuserGain[ROOM_DIFFUSERS], wet;
		GlidingValue dryGain[place::SPOTS];
		bool dryAtDistance = true; // the dry sound keeps the level of the direct one
		double dryTarget(int spot) const { return dryAtDistance ? cfg.direct_gain[spot] : 1.0; }
		void configure(const RoomConfig &config, bool heard, bool atDistance);
		EarlyReflections early;
		RoomKeyRenderer keys;
		bool prepared = false;
		bool untouched = true; // nothing has sounded since its reset, not even dry
		QuietGate gate;
		// Hands every path the configuration it goes to.
		void arrange();
		// Sets every glide at the configuration: for a room in which nothing is heard any more.
		void settle();
		void renderRoom(const SpotSignals &in, double &l, double &r, SpotSignals *meters);
		// Share of the room in what leaves; the rest is dry.
		void mixDry(const SpotSignals &in, double &l, double &r, SpotSignals *meters);
		double presence = 1.0, switchStep = 1.0;
	};
}

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/CoreConstants.hpp"
#include "core/GraphicEqualizerDesign.h"
#include "core/RoomAcoustics.h"
#include "models/LineLoss.hpp"
#include "models/RoomConfig.hpp"

namespace instrument
{
	// Each room line's loss per pass from the reverberation time of every octave band: -60 L / (fs T60) dB
	// (Jot & Chaigne 1991), a broadband gain at the strongest loss and a graphic equalizer for the rest, verified
	// never to exceed ROOM_MAX_LOOP_GAIN_DB at any frequency. Runs on the solver thread.
	class RoomLossDesign
	{
	public:
		// Reads room.line_lens and room.decay_lens, writes room.loss and room.decay_loss: every delay of the network
		// loses what its own length takes.
		static void design(const RoomAcoustics &acoustics, double sampleRate, RoomConfig &room);
		// Each input diffuser's gain: Dattorro's, or less when its own ring would outlast a share of the room's.
		static void designDiffusers(const RoomAcoustics &acoustics, double sampleRate, RoomConfig &room);
		// A diffuser's delay at this sample rate (Dattorro's delays are given at 29 761 Hz).
		static int diffuserDelay(int diffuser, double sampleRate);
		// What the air alone takes along a path of this length (ISO 9613-1): a direct sound's loss. A path that does
		// not recirculate is only held below unity gain.
		static void designAirPath(int lengthSamples, double sampleRate, LineLoss &out);

	private:
		using DesignTimes = double[GraphicEqualizerDesign::DESIGN_POINTS];

		// One delay's loss from a reverberation time on the equalizer's design grid, never above `ceilingDb`.
		static void designDelay(const DesignTimes &reverbTimes, int lengthSamples, double sampleRate, double ceilingDb, LineLoss &out);
	};
}

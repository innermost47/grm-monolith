// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/room/RoomNetworkDesign.h"
#include <algorithm>
#include <cmath>
#include "core/room/RoomDecayDiffusion.h"
#include "core/room/RoomLossDesign.h"

namespace instrument
{
	void RoomNetworkDesign::design(const RoomAcoustics &acoustics, double sampleRate, RoomConfig &room)
	{
		acoustics.geometry().lineLengths(sampleRate, room.line_lens);
		RoomDecayDiffusion::design(acoustics, sampleRate, room);
		RoomLossDesign::design(acoustics, sampleRate, room);
		RoomLossDesign::designDiffusers(acoustics, sampleRate, room);

		const double rt60 = acoustics.reverbTime(ROOM_BAND_CENTRES_HZ[ROOM_REFERENCE_BAND]);
		double g2_mean = 0.0;
		for (int i = 0; i < ROOM_LINES; ++i)
		{
			const double pass = room.line_lens[i] + room.decay_lens[i];
			g2_mean += std::pow(10.0, -2.0 * ROOM_RT60_DECADES * pass / (rt60 * sampleRate)) / ROOM_LINES;
		}

		const double critical = acoustics.criticalDistance(ROOM_BAND_CENTRES_HZ[ROOM_REFERENCE_BAND]);
		// With an orthogonal feedback matrix every line carries the same power, so the network's reverberant energy
		// for a unit input is <g^2> / (1 - <g^2>), <g^2> the lines' mean squared loss (each line loses g as it is
		// read; a pass lasts the line plus its decay all-pass, whose mean group delay is its own delay): scaled to the
		// diffuse field's 1 / rc^2 against the direct sound's 1 / r^2 (Hopkins-Stryker, DirectPathDesign).
		room.wet = std::sqrt((1.0 - g2_mean) / g2_mean) / critical;
	}
}

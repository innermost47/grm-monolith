// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/room/RoomDecayDiffusion.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include "core/room/GraphicEqualizerDesign.h"
#include "core/room/Primes.h"

namespace instrument
{
	double RoomDecayDiffusion::requiredOrder(const RoomAcoustics &acoustics, double sampleRate)
	{
		// The loss design's grid, so the longest reverberation is the one the network is made to reach.
		double longest = 0.0;
		for (int k = 0; k < GraphicEqualizerDesign::DESIGN_POINTS; ++k)
			longest = std::max(longest, acoustics.reverbTime(GraphicEqualizerDesign::designFrequency(k)));
		return ROOM_MODAL_DENSITY_SECONDS * longest * sampleRate;
	}

	void RoomDecayDiffusion::design(const RoomAcoustics &acoustics, double sampleRate, RoomConfig &room)
	{
		double lineOrder = 0.0;
		for (int len : room.line_lens)
			lineOrder += len;
		const double ratio = std::max(ROOM_DECAY_DIFFUSER_MIN_RATIO, requiredOrder(acoustics, sampleRate) / lineOrder - 1.0);

		int previous = 0;
		for (int i = 0; i < ROOM_LINES; ++i)
		{
			int len = Primes::next(std::max(static_cast<int>(std::ceil(ratio * room.line_lens[i])), previous + 1));
			while (std::find(std::begin(room.line_lens), std::end(room.line_lens), len) != std::end(room.line_lens))
				len = Primes::next(len + 1);
			room.decay_lens[i] = len;
			previous = len;
		}
	}

	void RoomDecayDiffusion::capacities(double sampleRate, int (&lengths)[ROOM_LINES])
	{
		const RoomGeometry geometry(ROOM_SIZE_MAX);
		BandAbsorption absorption;
		std::fill(std::begin(absorption), std::end(absorption), ROOM_ABSORPTION_MIN);
		RoomConfig room;
		geometry.lineLengths(sampleRate, room.line_lens);
		design(RoomAcoustics(geometry, absorption), sampleRate, room);
		std::copy(std::begin(room.decay_lens), std::end(room.decay_lens), std::begin(lengths));
	}
}

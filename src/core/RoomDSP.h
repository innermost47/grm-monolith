// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "core/CoreConstants.hpp"
#include "models/RoomConfig.hpp"

namespace instrument
{
	// Four-line Hadamard feedback delay network with a delayed, air-filtered direct path.
	class RoomDSP
	{
	public:
		// Allocates the delay lines (never on the audio thread), then resets.
		void prepare(double sampleRate);
		// Silences the room without allocating (the audio thread's safety net uses it).
		void reset();
		void applyConfig(const RoomConfig &config) { cfg = config; }
		void process(double in_l, double in_r, double &l, double &r);

	private:
		RoomConfig cfg;
		std::vector<double> line[ROOM_LINES];
		int pos[ROOM_LINES] = {0, 0, 0, 0};
		double smoothed_len[ROOM_LINES] = {0.0, 0.0, 0.0, 0.0};
		double smoothed_g[ROOM_LINES] = {0.0, 0.0, 0.0, 0.0};
		double lp[ROOM_LINES] = {0.0, 0.0, 0.0, 0.0};
		double hp[ROOM_LINES] = {0.0, 0.0, 0.0, 0.0};
		double dc_loop[ROOM_LINES] = {0.0, 0.0, 0.0, 0.0};
		std::vector<double> direct_l;
		std::vector<double> direct_r;
		int dpos = 0;
		double smoothed_ddelay = ROOM_DEFAULT_DIRECT_DELAY;
		double air_lp_l = 0.0;
		double air_lp_r = 0.0;
	};
}

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/RoomDSP.h"
#include <algorithm>
#include <cmath>

namespace instrument
{
	void RoomDSP::prepare(double)
	{
		for (auto &l : line)
			l.assign(ROOM_MAX_DELAY, 0.0);
		direct_l.assign(ROOM_MAX_DELAY, 0.0);
		direct_r.assign(ROOM_MAX_DELAY, 0.0);
		reset();
	}

	void RoomDSP::reset()
	{
		for (int i = 0; i < ROOM_LINES; ++i)
		{
			std::fill(line[i].begin(), line[i].end(), 0.0);
			pos[i] = 0;
			smoothed_len[i] = static_cast<double>(cfg.line_lens[i]);
			smoothed_g[i] = cfg.g[i];
			lp[i] = 0.0;
			hp[i] = 0.0;
			dc_loop[i] = 0.0;
		}
		std::fill(direct_l.begin(), direct_l.end(), 0.0);
		std::fill(direct_r.begin(), direct_r.end(), 0.0);
		dpos = 0;
		smoothed_ddelay = ROOM_DEFAULT_DIRECT_DELAY;
		air_lp_l = 0.0;
		air_lp_r = 0.0;
	}

	void RoomDSP::process(double in_l, double in_r, double &l, double &r)
	{
		if (direct_l.empty())
		{
			l = in_l;
			r = in_r;
			return;
		}

		smoothed_ddelay += ROOM_DIRECT_DELAY_SMOOTHING * (cfg.ddelay - smoothed_ddelay);
		double ddel = std::clamp(smoothed_ddelay, 1.0, (double)(ROOM_MAX_DELAY - 2));
		int ddel_int = static_cast<int>(ddel);
		double frac = ddel - ddel_int;

		direct_l[dpos] = in_l;
		direct_r[dpos] = in_r;

		const int directSize = static_cast<int>(direct_l.size());
		int rd1 = dpos - ddel_int;
		if (rd1 < 0)
			rd1 += directSize;
		int rd2 = rd1 - 1;
		if (rd2 < 0)
			rd2 += directSize;

		double dl = direct_l[rd1] * (1.0 - frac) + direct_l[rd2] * frac;
		double dr = direct_r[rd1] * (1.0 - frac) + direct_r[rd2] * frac;
		dpos = (dpos + 1) % directSize;

		air_lp_l = (1.0 - cfg.air_a) * dl + cfg.air_a * air_lp_l;
		air_lp_r = (1.0 - cfg.air_a) * dr + cfg.air_a * air_lp_r;
		double air_lp_m = 0.5 * (air_lp_l + air_lp_r);

		double o[ROOM_LINES];
		for (int i = 0; i < ROOM_LINES; ++i)
		{
			double targetLen = std::clamp(static_cast<double>(cfg.line_lens[i]), ROOM_MIN_SMOOTHED_LENGTH, static_cast<double>(ROOM_MAX_DELAY - 2));
			smoothed_len[i] += ROOM_LINE_LENGTH_SMOOTHING * (targetLen - smoothed_len[i]);

			int lenInt = static_cast<int>(smoothed_len[i]);
			double lenFrac = smoothed_len[i] - lenInt;

			int r1 = pos[i] - lenInt;
			while (r1 < 0)
				r1 += ROOM_MAX_DELAY;
			int r2 = r1 - 1;
			if (r2 < 0)
				r2 += ROOM_MAX_DELAY;

			double tap = line[i][r1] * (1.0 - lenFrac) + line[i][r2] * lenFrac;

			lp[i] += ROOM_LOOP_LOWPASS * (tap - lp[i]);
			hp[i] = lp[i] - dc_loop[i];
			dc_loop[i] += ROOM_LOOP_DC_RATE * hp[i];
			o[i] = hp[i];
		}

		double y[ROOM_LINES] = {
			0.5 * (o[0] + o[1] + o[2] + o[3]),
			0.5 * (o[0] - o[1] + o[2] - o[3]),
			0.5 * (o[0] + o[1] - o[2] - o[3]),
			0.5 * (o[0] - o[1] - o[2] + o[3])};

		double wetL = 0.0, wetR = 0.0;
		for (int i = 0; i < ROOM_LINES; ++i)
		{
			wetL += ROOM_LEFT_TAPS[i] * o[i];
			wetR += ROOM_RIGHT_TAPS[i] * o[i];

			double targetG = std::min(cfg.g[i], ROOM_MAX_FEEDBACK);
			smoothed_g[i] += ROOM_FEEDBACK_SMOOTHING * (targetG - smoothed_g[i]);

			double nextSample = smoothed_g[i] * y[i] + ROOM_INPUT_GAINS[i] * air_lp_m;
			line[i][pos[i]] = std::clamp(nextSample, -ROOM_LINE_LIMIT, ROOM_LINE_LIMIT);
			pos[i] = (pos[i] + 1) % ROOM_MAX_DELAY;
		}

		double dry_l = cfg.direct_gain * air_lp_l;
		double dry_r = cfg.direct_gain * air_lp_r;
		double safeWet = std::min(cfg.wet, ROOM_MAX_WET);
		l = dry_l + safeWet * wetL;
		r = dry_r + safeWet * wetR;
	}
}

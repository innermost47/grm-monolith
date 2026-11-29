// SPDX - License - Identifier : AGPL - 3.0 - or -later
// Copyright(C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include <cmath>
#include <algorithm>

namespace grmg
{
	struct RoomConfig
	{
		static constexpr int LINES = 4;
		int line_lens[LINES] = { 1499, 1951, 2551, 3187 };
		double g[LINES] = { 0.85, 0.85, 0.85, 0.85 };
		int ddelay = 280;
		double direct_gain = 0.5;
		double wet = 0.25;
		double air_a = 0.2;
		double key = -1.0;
	};

	class RoomDSP
	{
	public:
		static constexpr int MAX_DELAY = 192000;

		void prepare(double)
		{
			for (int i = 0; i < RoomConfig::LINES; ++i)
			{
				line[i].assign(MAX_DELAY, 0.0);
				pos[i] = 0;
				smoothed_len[i] = static_cast<double>(cfg.line_lens[i]);
				smoothed_g[i] = cfg.g[i];
				lp[i] = 0.0;
				hp[i] = 0.0;
				dc_loop[i] = 0.0;
			}
			direct_l.assign(MAX_DELAY, 0.0);
			direct_r.assign(MAX_DELAY, 0.0);
			dpos = 0;
			smoothed_ddelay = 280.0;
			air_lp_l = 0.0;
			air_lp_r = 0.0;
			dc_in_x = 0.0;
			dc_in_y = 0.0;
		}

		void applyConfig(const RoomConfig& c) { cfg = c; }

		void process(double in_l, double in_r, double& l, double& r)
		{
			if (direct_l.empty())
			{
				l = in_l;
				r = in_r;
				return;
			}

			double in_m = 0.5 * (in_l + in_r);
			double in_clean = in_m - dc_in_x + 0.997 * dc_in_y;
			dc_in_x = in_m;
			dc_in_y = in_clean;

			smoothed_ddelay += 0.002 * (cfg.ddelay - smoothed_ddelay);
			double ddel = std::clamp(smoothed_ddelay, 1.0, (double)(MAX_DELAY - 2));
			int ddel_int = static_cast<int>(ddel);
			double frac = ddel - ddel_int;

			direct_l[dpos] = in_l;
			direct_r[dpos] = in_r;

			int rd1 = dpos - ddel_int;
			if (rd1 < 0) rd1 += (int)direct_l.size();
			int rd2 = rd1 - 1;
			if (rd2 < 0) rd2 += (int)direct_l.size();

			double dl = direct_l[rd1] * (1.0 - frac) + direct_l[rd2] * frac;
			double dr = direct_r[rd1] * (1.0 - frac) + direct_r[rd2] * frac;
			dpos = (dpos + 1) % (int)direct_l.size();

			air_lp_l = (1.0 - cfg.air_a) * dl + cfg.air_a * air_lp_l;
			air_lp_r = (1.0 - cfg.air_a) * dr + cfg.air_a * air_lp_r;
			double air_lp_m = 0.5 * (air_lp_l + air_lp_r);

			double o[RoomConfig::LINES];
			for (int i = 0; i < RoomConfig::LINES; ++i)
			{
				double targetLen = std::clamp(static_cast<double>(cfg.line_lens[i]), 64.0, static_cast<double>(MAX_DELAY - 2));
				smoothed_len[i] += 0.0005 * (targetLen - smoothed_len[i]);

				int lenInt = static_cast<int>(smoothed_len[i]);
				double lenFrac = smoothed_len[i] - lenInt;

				int r1 = pos[i] - lenInt;
				while (r1 < 0) r1 += MAX_DELAY;
				int r2 = r1 - 1;
				if (r2 < 0) r2 += MAX_DELAY;

				double tap = line[i][r1] * (1.0 - lenFrac) + line[i][r2] * lenFrac;

				lp[i] += 0.7 * (tap - lp[i]);
				hp[i] = lp[i] - dc_loop[i];
				dc_loop[i] += 0.01 * hp[i];
				o[i] = hp[i];
			}

			double y[RoomConfig::LINES] = {
				0.5 * (o[0] + o[1] + o[2] + o[3]),
				0.5 * (o[0] - o[1] + o[2] - o[3]),
				0.5 * (o[0] + o[1] - o[2] - o[3]),
				0.5 * (o[0] - o[1] - o[2] + o[3])
			};

			static const double B_IN[RoomConfig::LINES] = { 1.0, -1.0, 1.0, -1.0 };

			for (int i = 0; i < RoomConfig::LINES; ++i)
			{
				double targetG = std::min(cfg.g[i], 0.985);
				smoothed_g[i] += 0.001 * (targetG - smoothed_g[i]);

				double nextSample = smoothed_g[i] * y[i] + B_IN[i] * air_lp_m;
				line[i][pos[i]] = std::clamp(nextSample, -3.0, 3.0);
				pos[i] = (pos[i] + 1) % MAX_DELAY;
			}

			double dry_l = cfg.direct_gain * air_lp_l;
			double dry_r = cfg.direct_gain * air_lp_r;
			double safeWet = std::min(cfg.wet, 1.0);
			l = dry_l + safeWet * (o[0] + o[2]);
			r = dry_r + safeWet * (o[1] + o[3]);
		}

	private:
		RoomConfig cfg;
		std::vector<double> line[RoomConfig::LINES];
		int pos[RoomConfig::LINES] = { 0, 0, 0, 0 };
		double smoothed_len[RoomConfig::LINES] = { 1499.0, 1951.0, 2551.0, 3187.0 };
		double smoothed_g[RoomConfig::LINES] = { 0.85, 0.85, 0.85, 0.85 };
		double lp[RoomConfig::LINES] = { 0, 0, 0, 0 };
		double hp[RoomConfig::LINES] = { 0, 0, 0, 0 };
		double dc_loop[RoomConfig::LINES] = { 0, 0, 0, 0 };
		std::vector<double> direct_l;
		std::vector<double> direct_r;
		int dpos = 0;
		double smoothed_ddelay = 280.0;
		double air_lp_l = 0.0;
		double air_lp_r = 0.0;
		double dc_in_x = 0.0, dc_in_y = 0.0;
	};
}
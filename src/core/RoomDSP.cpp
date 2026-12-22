// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/RoomDSP.h"
#include <algorithm>
#include <cmath>
#include "core/DirectPathDesign.h"
#include "core/RoomDecayDiffusion.h"
#include "core/RoomGeometry.h"
#include "core/RoomLossDesign.h"

namespace instrument
{
	namespace
	{
		constexpr int parity(int bits)
		{
			int odd = 0;
			for (; bits != 0; bits &= bits - 1)
				odd ^= 1;
			return odd;
		}

		// Row `row` of the 16x16 Sylvester Hadamard matrix, at column k: +1 or -1.
		constexpr double walshSign(int row, int k) { return parity(row & k) != 0 ? -1.0 : 1.0; }

		// Input signs: v (x) v with v = (1, 1, 1, -1), an eigenvector of the normalised 4x4 Hadamard matrix, so of
		// H16 = H4 (x) H4 too: the input stays evenly spread over the lines at every recirculation.
		constexpr double inputSign(int k)
		{
			constexpr double v[4] = {1.0, 1.0, 1.0, -1.0};
			return v[k >> 2] * v[k & 3];
		}

		// Output taps: the input signs times two different Walsh rows, so the channels are orthogonal to each other
		// and each sums every line once (equal energy, the network's whole reverberant energy).
		constexpr int LEFT_WALSH_ROW = 1;
		constexpr int RIGHT_WALSH_ROW = 2;

		// In-place fast Walsh-Hadamard transform, normalised (orthogonal: energy preserving).
		void hadamard(std::array<double, ROOM_LINES> &y)
		{
			for (int half = 1; half < ROOM_LINES; half *= 2)
			{
				for (int start = 0; start < ROOM_LINES; start += 2 * half)
				{
					for (int j = start; j < start + half; ++j)
					{
						const double a = y[static_cast<size_t>(j)], b = y[static_cast<size_t>(j + half)];
						y[static_cast<size_t>(j)] = a + b;
						y[static_cast<size_t>(j + half)] = a - b;
					}
				}
			}
			for (double &v : y)
				v *= ROOM_INPUT_GAIN; // 1 / sqrt(16)
		}
	}

	void RoomDSP::prepare(double sampleRate)
	{
		const int longestLine = RoomGeometry::longestLine(sampleRate);
		int decayCapacities[ROOM_LINES];
		RoomDecayDiffusion::capacities(sampleRate, decayCapacities);
		for (int i = 0; i < ROOM_LINES; ++i)
		{
			lines[i].prepare(longestLine, ROOM_MIN_SMOOTHED_LENGTH);
			decays[i].prepare(decayCapacities[i]);
		}
		for (int d = 0; d < ROOM_DIFFUSERS; ++d)
			diffusers[d].prepare(RoomLossDesign::diffuserDelay(d, sampleRate));
		const int directCapacity = DirectPathDesign::capacity(sampleRate);
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			directLeft[m].prepare(directCapacity, 1.0);
			directRight[m].prepare(directCapacity, 1.0);
		}
		early.prepare(sampleRate);
		keys.prepare(sampleRate);
		gate.prepare(sampleRate, ROOM_REST_SECONDS);
		switchStep = 1.0 / std::max(1.0, ROOM_SWITCH_SECONDS * sampleRate);
		prepared = true;
		reset();
	}

	void RoomDSP::reset()
	{
		for (int i = 0; i < ROOM_LINES; ++i)
		{
			lines[i].reset(cfg.line_lens[i], cfg.loss[i].gain);
			decays[i].reset(cfg.decay_lens[i], cfg.decay_loss[i].gain);
		}
		for (auto &d : diffusers)
			d.reset();
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			directLeft[m].reset(cfg.direct_len[m], cfg.direct_loss[m].gain);
			directRight[m].reset(cfg.direct_len[m], cfg.direct_loss[m].gain);
		}
		early.reset(cfg);
		keys.reset();
		untouched = true;
		settle();
		gate.rest();
	}

	void RoomDSP::settle()
	{
		for (int i = 0; i < ROOM_LINES; ++i)
		{
			lines[i].settle(cfg.line_lens[i], cfg.loss[i].gain);
			decays[i].settle(cfg.decay_lens[i], cfg.decay_loss[i].gain);
		}
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			directLeft[m].settle(cfg.direct_len[m], cfg.direct_loss[m].gain);
			directRight[m].settle(cfg.direct_len[m], cfg.direct_loss[m].gain);
			directGain[m].snap(cfg.direct_gain[m]);
		}
		early.settle(cfg);
		if (!untouched)
			return; // the modules may be sounding dry
		for (int m = 0; m < NUM_MODULES; ++m)
			dryGain[m].snap(dryTarget(m));
		presence = cfg.heard ? 1.0 : 0.0;
	}

	void RoomDSP::applyConfig(const RoomConfig &config)
	{
		configure(config, true, true);
	}

	void RoomDSP::applyConfig(const RoomConfig &config, bool heard)
	{
		configure(config, heard, false);
	}

	void RoomDSP::configure(const RoomConfig &config, bool heard, bool atDistance)
	{
		dryAtDistance = atDistance;
		cfg = config;
		cfg.heard = config.heard && heard;
		if (prepared && gate.resting())
			settle(); // it takes its new shape in its sleep
	}

	void RoomDSP::readLines(LineValues &out)
	{
		for (int i = 0; i < ROOM_LINES; ++i)
		{
			const double lost = lines[i].read(cfg.line_lens[i], cfg.loss[i]);
			out[static_cast<size_t>(i)] = decays[i].process(lost, cfg.decay_lens[i], ROOM_DECAY_DIFFUSER_GAIN, cfg.decay_loss[i]);
		}
	}

	void RoomDSP::process(const ModuleSignals &in, double &l, double &r)
	{
		if (!prepared)
		{
			l = r = 0.0;
			for (int m = 0; m < NUM_MODULES; ++m)
			{
				l += in.left[m];
				r += in.right[m];
			}
			return;
		}

		// Once out of hearing, the room dies away on its own, then costs nothing.
		if (!cfg.heard && presence <= 0.0)
		{
			if (!gate.resting())
				renderRoom({}, l, r);
			mixDry(in, l, r);
			return;
		}
		presence = std::clamp(presence + (cfg.heard ? switchStep : -switchStep), 0.0, 1.0);
		renderRoom(in, l, r);
		mixDry(in, l, r);
	}

	void RoomDSP::renderRoom(const ModuleSignals &in, double &l, double &r)
	{
		double fedLevel = keys.idle() ? 0.0 : 1.0;
		for (int m = 0; m < NUM_MODULES; ++m)
			fedLevel = std::max({fedLevel, std::abs(in.source[m]), std::abs(in.left[m]), std::abs(in.right[m])});
		if (gate.resting() && fedLevel < ROOM_REST_LEVEL)
		{
			l = r = 0.0;
			return;
		}
		untouched = false;
		// Each module reaches the listener after its own travel, through the air.
		const auto arrivals = keys.take();
		double directL = arrivals.directLeft, directR = arrivals.directRight;
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			const double gain = directGain[m].toward(cfg.direct_gain[m], ROOM_LOSS_SMOOTHING);
			directL += gain * directLeft[m].read(cfg.direct_len[m], cfg.direct_loss[m]);
			directR += gain * directRight[m].read(cfg.direct_len[m], cfg.direct_loss[m]);
			directLeft[m].write(in.left[m]);
			directRight[m].write(in.right[m]);
		}
		// Then its reflections from the walls, the floor and the ceiling; the diffuse field it feeds from the moment
		// it is heard does not depend on where it stands (it depends on the source's power alone).
		double earlyL, earlyR, fed;
		early.process(in.source, cfg, earlyL, earlyR, fed, arrivals);

		double diffused = fed;
		for (int d = 0; d < ROOM_DIFFUSERS; ++d)
			diffused = diffusers[d].process(diffused, cfg.diffuser_gain[d]);

		LineValues o;
		readLines(o);
		LineValues y = o;
		hadamard(y);

		double wetL = 0.0, wetR = 0.0;
		for (size_t i = 0; i < ROOM_LINES; ++i)
		{
			const int k = static_cast<int>(i);
			wetL += inputSign(k) * walshSign(LEFT_WALSH_ROW, k) * o[i];
			wetR += inputSign(k) * walshSign(RIGHT_WALSH_ROW, k) * o[i];
			lines[i].write(y[i] + inputSign(k) * ROOM_INPUT_GAIN * diffused);
		}

		l = directL + earlyL + cfg.wet * wetL;
		r = directR + earlyR + cfg.wet * wetR;
		gate.observe(std::max({fedLevel, std::abs(l), std::abs(r)}), ROOM_REST_LEVEL);
	}

	void RoomDSP::mixDry(const ModuleSignals &in, double &l, double &r)
	{
		if (presence >= 1.0)
		{
			for (int m = 0; m < NUM_MODULES; ++m)
				dryGain[m].snap(dryTarget(m));
			return;
		}
		double dryL = 0.0, dryR = 0.0;
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			untouched = untouched && in.left[m] == 0.0 && in.right[m] == 0.0;
			const double gain = dryGain[m].toward(dryTarget(m), ROOM_LOSS_SMOOTHING);
			dryL += gain * in.left[m];
			dryR += gain * in.right[m];
		}
		l = presence * l + (1.0 - presence) * dryL;
		r = presence * r + (1.0 - presence) * dryR;
	}
}

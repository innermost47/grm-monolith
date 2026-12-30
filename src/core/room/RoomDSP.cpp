// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/room/RoomDSP.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include "core/room/DirectPathDesign.h"
#include "core/room/RoomDecayDiffusion.h"
#include "core/room/RoomGeometry.h"
#include "core/room/RoomLossDesign.h"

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

		// How one spot is heard, set aside while the rest of the room changes.
		struct SpotPath
		{
			double length = 0.0, gain = 0.0;
			LineLoss loss;
			std::array<ImageTap, ROOM_IMAGE_SOURCES> images;

			void read(const RoomConfig &room, int spot)
			{
				length = room.direct_len[spot];
				gain = room.direct_gain[spot];
				loss = room.direct_loss[spot];
				std::copy_n(room.images[spot], ROOM_IMAGE_SOURCES, images.begin());
			}
			void write(RoomConfig &room, int spot) const
			{
				room.direct_len[spot] = length;
				room.direct_gain[spot] = gain;
				room.direct_loss[spot] = loss;
				std::copy(images.begin(), images.end(), room.images[spot]);
			}
		};

		// In-place fast Walsh-Hadamard transform, normalised (orthogonal: energy preserving).
		void hadamard(double (&y)[ROOM_LINES])
		{
			for (int half = 1; half < ROOM_LINES; half *= 2)
			{
				for (int start = 0; start < ROOM_LINES; start += 2 * half)
				{
					for (int j = start; j < start + half; ++j)
					{
						const double a = y[j], b = y[j + half];
						y[j] = a + b;
						y[j + half] = a - b;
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
			lines.prepare(i, longestLine, ROOM_MIN_SMOOTHED_LENGTH);
			decays.prepare(i, decayCapacities[i]);
		}
		for (int d = 0; d < ROOM_DIFFUSERS; ++d)
			diffusers[d].prepare(RoomLossDesign::diffuserDelay(d, sampleRate));
		const int directCapacity = DirectPathDesign::capacity(sampleRate);
		for (int i = 0; i < 2 * place::SPOTS; ++i)
			direct.prepare(i, directCapacity, 1.0);
		early.prepare(sampleRate);
		keys.prepare(sampleRate);
		gate.prepare(sampleRate, ROOM_REST_SECONDS);
		switchStep = 1.0 / std::max(1.0, ROOM_SWITCH_SECONDS * sampleRate);
		prepared = true;
		reset();
	}

	void RoomDSP::reset()
	{
		spots = cfg.spots;
		arrange();
		lines.reset();
		decays.reset();
		for (auto &d : diffusers)
			d.reset();
		direct.reset();
		early.reset(cfg);
		keys.reset();
		untouched = true;
		settle();
		gate.rest();
	}

	void RoomDSP::arrange()
	{
		for (int i = 0; i < ROOM_LINES; ++i)
		{
			lines.configure(i, cfg.line_lens[i], cfg.loss[i]);
			decays.configure(i, cfg.decay_lens[i], cfg.decay_loss[i]);
		}
		for (int m = 0; m < place::SPOTS; ++m)
			for (int side = 0; side < 2; ++side)
				direct.configure(2 * m + side, cfg.direct_len[m], cfg.direct_loss[m]);
		early.configure(cfg);
	}

	void RoomDSP::settle()
	{
		lines.settle();
		decays.settle();
		direct.settle();
		for (int m = 0; m < place::SPOTS; ++m)
			directGain[m].snap(cfg.direct_gain[m]);
		early.settle(cfg);
		for (int d = 0; d < ROOM_DIFFUSERS; ++d)
			diffuserGain[d].snap(cfg.diffuser_gain[d]);
		wet.snap(cfg.wet);
		if (!untouched)
			return; // the modules may be sounding dry
		for (int m = 0; m < place::SPOTS; ++m)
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
		if (gate.resting())
			spots = config.spots;
		std::array<SpotPath, place::SPOTS> left; // by those who have gone, whose last sound is still on its way
		for (int s = config.spots; s < spots; ++s)
			left[static_cast<std::size_t>(s)].read(cfg, s);
		cfg = config;
		for (int s = config.spots; s < spots; ++s)
			left[static_cast<std::size_t>(s)].write(cfg, s);
		cfg.heard = config.heard && heard;
		spots = std::max(spots, cfg.spots);
		if (!prepared)
			return;
		arrange();
		if (gate.resting())
			settle(); // it takes its new shape in its sleep
	}

	// Glide the direct path and the reflected paths together. The solver owns the air filter.
	void RoomDSP::move(int module, double metres, double sampleRate)
	{
		cfg.direct_gain[module] = 1.0 / metres;
		cfg.direct_len[module] = metres / SPEED_OF_SOUND * sampleRate;
		keys.move(module, metres, cfg.direct_len[module], cfg.images[module]);
		for (int side = 0; side < 2; ++side)
			direct.move(2 * module + side, cfg.direct_len[module]);
	}

	void RoomDSP::process(const SpotSignals &in, double &l, double &r, SpotSignals *meters)
	{
		if (meters)
			*meters = {};
		if (!prepared)
		{
			if (meters)
				*meters = in;
			l = r = 0.0;
			for (int m = 0; m < spots; ++m)
			{
				l += in.left[m];
				r += in.right[m];
			}
			return;
		}

		// Once out of hearing, the room dies away on its own, then costs nothing.
		if (!cfg.heard && presence <= 0.0)
		{
			// When the room sleeps, mixDry must not blend the caller's uninitialised output into the dry path.
			l = r = 0.0;
			if (!gate.resting())
				renderRoom({}, l, r, nullptr);
			mixDry(in, l, r, meters);
			return;
		}
		presence = std::clamp(presence + (cfg.heard ? switchStep : -switchStep), 0.0, 1.0);
		renderRoom(in, l, r, meters);
		mixDry(in, l, r, meters);
	}

	void RoomDSP::renderRoom(const SpotSignals &in, double &l, double &r, SpotSignals *meters)
	{
		double fedLevel = keys.idle() ? 0.0 : 1.0;
		for (int m = 0; m < spots; ++m)
			fedLevel = std::max({fedLevel, std::abs(in.source[m]), std::abs(in.left[m]), std::abs(in.right[m])});
		if (gate.resting() && fedLevel < ROOM_REST_LEVEL)
		{
			l = r = 0.0;
			return;
		}
		untouched = false;
		// Each source reaches the listener after its own travel, through the air.
		const auto arrivals = keys.take();
		double directL = arrivals.directLeft, directR = arrivals.directRight;
		double travelled[2 * place::SPOTS];
		direct.read(travelled, 2 * spots);
		for (int m = 0; m < spots; ++m)
		{
			const double gain = directGain[m].toward(cfg.direct_gain[m], ROOM_LOSS_SMOOTHING);
			directL += gain * travelled[2 * m];
			directR += gain * travelled[2 * m + 1];
			if (meters)
			{
				meters->left[m] = presence * (gain * travelled[2 * m] + (m < NUM_MODULES ? arrivals.keyLeft[m] : 0.0));
				meters->right[m] = presence * (gain * travelled[2 * m + 1] + (m < NUM_MODULES ? arrivals.keyRight[m] : 0.0));
				meters->source[m] = in.source[m];
			}
			direct.write(2 * m, in.left[m]);
			direct.write(2 * m + 1, in.right[m]);
		}
		// Then its reflections from the walls, the floor and the ceiling; the diffuse field it feeds from the moment
		// it is heard does not depend on where it stands (it depends on the source's power alone).
		double earlyL, earlyR, fed;
		early.process(in.source, spots, cfg, earlyL, earlyR, fed, arrivals);

		double diffused = fed;
		for (int d = 0; d < ROOM_DIFFUSERS; ++d)
			diffused = diffusers[d].process(diffused, diffuserGain[d].toward(cfg.diffuser_gain[d], ROOM_LOSS_SMOOTHING));

		// Each line's output: its delayed sample through its loss, then through its decay all-pass.
		double o[ROOM_LINES], y[ROOM_LINES];
		lines.read(o);
		decays.process(o, ROOM_DECAY_DIFFUSER_GAIN);
		std::copy(std::begin(o), std::end(o), y);
		hadamard(y);

		double wetL = 0.0, wetR = 0.0;
		for (int k = 0; k < ROOM_LINES; ++k)
		{
			wetL += inputSign(k) * walshSign(LEFT_WALSH_ROW, k) * o[k];
			wetR += inputSign(k) * walshSign(RIGHT_WALSH_ROW, k) * o[k];
			lines.write(k, y[k] + inputSign(k) * ROOM_INPUT_GAIN * diffused);
		}

		const double field = wet.toward(cfg.wet, ROOM_LOSS_SMOOTHING);
		l = directL + earlyL + field * wetL;
		r = directR + earlyR + field * wetR;
		gate.observe(std::max({fedLevel, std::abs(l), std::abs(r)}), ROOM_REST_LEVEL);
	}

	void RoomDSP::mixDry(const SpotSignals &in, double &l, double &r, SpotSignals *meters)
	{
		if (presence >= 1.0)
		{
			for (int m = 0; m < spots; ++m)
				dryGain[m].snap(dryTarget(m));
			return;
		}
		double dryL = 0.0, dryR = 0.0;
		for (int m = 0; m < spots; ++m)
		{
			untouched = untouched && in.left[m] == 0.0 && in.right[m] == 0.0;
			const double gain = dryGain[m].toward(dryTarget(m), ROOM_LOSS_SMOOTHING);
			dryL += gain * in.left[m];
			dryR += gain * in.right[m];
			if (meters)
			{
				meters->left[m] += (1.0 - presence) * gain * in.left[m];
				meters->right[m] += (1.0 - presence) * gain * in.right[m];
			}
		}
		l = presence * l + (1.0 - presence) * dryL;
		r = presence * r + (1.0 - presence) * dryR;
	}
}

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/mix/InputConstants.hpp"
#include "core/mix/PanLaw.h"
#include "core/mix/MixerConstants.hpp"
#include "core/mix/VoiceCompressor.h"
#include "core/bodies/SympathyGuard.h"
#include "models/bodies/AnsweringBodies.hpp"
#include "models/mix/OutputBuses.hpp"
#include "models/modules/SeatPlan.hpp"
#include "models/engine/SpotSignals.hpp"
#include "models/mix/StereoOutput.hpp"

namespace instrument
{
	// An external signal enters the same room and excites the shared unplayed bodies. No return to the input.
	class AudioInput
	{
	public:
		void prepare(double rate)
		{
			compressor.prepare(rate);
			for (auto &guard : guards)
				guard.prepare(rate);
			fullScale = std::pow(10.0, -MASTER_HEADROOM_DB / DB_PER_AMPLITUDE_DECADE);
			reset();
		}
		void reset()
		{
			compressor.reset();
			for (auto &guard : guards)
				guard.reset();
			source = 0;
			open = 0.0;
			lastLeft = lastRight = 0.0;
			std::fill_n(ties, NUM_MODULES, 0.0);
		}
		bool active() const { return source != 0; }
		void configure(const SeatPlan &plan)
		{
			PanLaw::gains(plan.place.pan, panL, panR);
			if (!active())
			{
				left = panL;
				right = panR;
				amount = plan.compression;
			}
		}

		// Returns what was played in input units, before mix headroom, pan and compression.
		StereoOutput read(const SeatPlan &plan, int p, int sample, const OutputBuses &bus, double gain, double gate, double master, SpotSignals &out, AnsweringBodies &bodies)
		{
			if (!active() && !plan.source)
				return {};
			const auto available = [&](int code)
			{
				return code && bus.inputs[input::channel(code)] && (!input::stereo(code) || bus.inputs[input::channel(code) + 1]);
			};
			const int target = available(plan.source) ? plan.source : 0;
			if (source != target && open <= 0.0)
			{
				source = target;
				for (auto &guard : guards)
					guard.reset();
			}
			if (!active())
			{
				out.source[p] = out.left[p] = out.right[p] = 0.0;
				return {};
			}
			open = std::clamp(open + (source == target ? mixer::GATE_SMOOTHING : -mixer::GATE_SMOOTHING), 0.0, 1.0);
			const bool stereo = input::stereo(source);
			if (available(source))
			{
				const int c = input::channel(source);
				lastLeft = bus.inputs[c][sample];
				lastRight = stereo ? bus.inputs[c + 1][sample] : lastLeft;
				if (!std::isfinite(lastLeft) || !std::isfinite(lastRight))
					lastLeft = lastRight = 0.0;
			}
			const auto glide = [](double &v, double to) { v += mixer::GATE_SMOOTHING * (to - v); return v; };
			const double scale = gain * fullScale * open;
			const double l = lastLeft * scale * glide(left, panL), r = lastRight * scale * glide(right, panR);
			const double reduction = compressor.gainFor(l * master, r * master);
			const double compressed = 1.0 + glide(amount, plan.compression) * (reduction - 1.0);
			const double mono = (lastLeft + lastRight) * 0.5 * compressed;
			out.source[p] = mono * scale * gate;
			out.left[p] = l * compressed * gate;
			out.right[p] = r * compressed * gate;
			const double signal = std::clamp(mono * gain * open, -1.0, 1.0);
			for (int m = 0; m < NUM_MODULES; ++m)
			{
				if (plan.ties[m] == 0.0 && ties[m] < 1e-8)
				{
					if (ties[m] != 0.0)
						guards[m].reset();
					ties[m] = 0.0;
					continue;
				}
				// Full scale represents a normalized driver stroke. Bound its force even with a hot preamp.
				const double drive = signal * glide(ties[m], plan.ties[m]) * guards[m].advance(signal, bodies.response[m]);
				if (std::abs(drive) > 1e-8)
				{
					bodies.called[m] = true;
					bodies.push[m] += drive * DRIVE;
				}
			}
			const double heard = gain * open * gate;
			return {lastLeft * heard, lastRight * heard};
		}

	private:
		static constexpr double DRIVE = 0.01; // N per full-scale stroke at maximum coupling
		VoiceCompressor compressor;
		SympathyGuard guards[NUM_MODULES];
		int source = 0;
		double fullScale = 1.0, open = 0.0, amount = 0.0, left = 0.0, right = 0.0, panL = 0.0, panR = 0.0;
		double lastLeft = 0.0, lastRight = 0.0, ties[NUM_MODULES]{};
	};
}

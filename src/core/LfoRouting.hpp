// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/LfoGenerator.h"
#include "models/LfoTarget.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace instrument
{
	// One outgoing edge per source, at most one incoming edge per parameter.
	// Use the same graph for the voice, the knob previews and the destination picker.
	class LfoRouting
	{
	public:
		using Settings = std::array<LfoParams, LFOS_PER_MODULE>;
		using Oscillators = std::array<LfoGenerator, LFOS_PER_MODULE>;

		explicit LfoRouting(const Settings &slots)
		{
			owner.fill(-1);
			// Stable priority for conflicting host automation or old presets.
			for (int s = 0; s < LFOS_PER_MODULE; ++s)
			{
				const int t = slots[s].target;
				if (t != LfoNone && available(s, t))
				{
					targets[s] = t;
					owner[t] = s;
				}
			}
		}

		bool available(int source, int target) const
		{
			if (target == LfoNone)
				return true;
			if (target < 0 || target >= LFO_TARGET_COUNT || (owner[target] >= 0 && owner[target] != source))
				return false;
			while (target >= LfoRateBase)
			{
				const int dest = (target - LfoRateBase) % LFOS_PER_MODULE;
				if (dest == source)
					return false;
				target = targets[dest];
			}
			return true;
		}

		bool assigned(int target) const { return owner[target] >= 0; }
		double amount(int target) const { return values[target]; }

		void advance(const Settings &slots, Oscillators &osc, double dt, double ppq, double bpm)
		{
			values.fill(0.0);
			done.fill(false);
			for (int s = 0; s < LFOS_PER_MODULE; ++s)
				if (targets[s] != LfoNone)
					evaluate(s, slots, osc, dt, ppq, bpm);
		}

		bool active(int target) const { return assigned(target) && running[owner[target]]; }

	private:
		// Follow the upstream edges first. Cycle rejection bounds the stack by the slot count.
		void evaluate(int slot, const Settings &slots, Oscillators &osc, double dt, double ppq, double bpm)
		{
			if (done[slot])
				return;
			done[slot] = true;
			auto p = slots[slot];
			const int rate = LfoRateBase + slot, depth = LfoDepthBase + slot;
			for (const int input : {rate, depth})
				if (assigned(input))
					evaluate(owner[input], slots, osc, dt, ppq, bpm);
			if (active(rate))
			{
				if (p.syncToBpm)
					p.syncDivision = std::clamp(p.syncDivision + static_cast<int>(std::round(values[rate] * LFO_DIVISION_SWING)), 0, LFO_SYNC_DIVISION_COUNT - 1);
				else
					p.rate = std::clamp(p.rate * std::exp2(values[rate] * LFO_RATE_OCTAVES), LFO_RATE_MIN, LFO_RATE_MAX);
			}
			p.depth = std::clamp(p.depth + values[depth] * LFO_UNIT_DEPTH, 0.0, 1.0);
			running[slot] = LfoGenerator::isActive(p);
			if (running[slot])
				values[targets[slot]] = osc[slot].advance(p, dt, ppq, bpm);
		}

		std::array<int, LFOS_PER_MODULE> targets{};
		std::array<int, LFO_TARGET_COUNT> owner{};
		std::array<double, LFO_TARGET_COUNT> values{};
		std::array<bool, LFOS_PER_MODULE> done{}, running{};
	};
}

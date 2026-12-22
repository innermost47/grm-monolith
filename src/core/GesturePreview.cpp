// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/GesturePreview.h"
#include <cmath>
#include "core/CoreConstants.hpp"
#include "core/ParameterRegistry.h"

namespace instrument
{
	GesturePreview::GesturePreview(juce::AudioProcessorValueTreeState &state)
	{
		for (int m = 0; m < NUM_MODULES; ++m)
			for (int s = 0; s < LFOS_PER_MODULE; ++s)
			{
				const juce::String prefix(ParameterRegistry::lfoPrefix(ParameterRegistry::modulePrefix(m), s));
				const auto read = [&](const char *id) { return state.getRawParameterValue(prefix + id); };
				sources[at(m, s)] = {read("lfo_wave"), read("lfo_target"), read("lfo_rate"), read("lfo_depth"),
									 read("lfo_sync"), read("lfo_sync_division"), read(LFO_TRIPLET_ID)};
				auto &oscillator = oscillators[static_cast<std::size_t>(m)][static_cast<std::size_t>(s)];
				oscillator.seed(LFO_CHAOS_SEED + static_cast<unsigned>(m + s * NUM_MODULES));
				oscillator.reset();
			}
	}

	LfoParams GesturePreview::settings(int module, int slot) const
	{
		const auto &source = sources[at(module, slot)];
		LfoParams p;
		p.wave = static_cast<int>(std::lround(source.wave->load()));
		p.target = static_cast<int>(std::lround(source.target->load()));
		p.rate = source.rate->load();
		p.depth = source.depth->load();
		p.syncToBpm = source.sync->load() >= 0.5f;
		p.syncDivision = static_cast<int>(std::lround(source.division->load()));
		p.triplet = source.triplet->load() >= 0.5f;
		p.barQuarters = bar;
		return p;
	}

	LfoRouting::Settings GesturePreview::settingsOf(int module) const
	{
		LfoRouting::Settings all;
		for (int s = 0; s < LFOS_PER_MODULE; ++s)
			all[static_cast<std::size_t>(s)] = settings(module, s);
		return all;
	}

	bool GesturePreview::available(int module, int slot, int target) const
	{
		return LfoRouting(settingsOf(module)).available(slot, target);
	}

	void GesturePreview::advance(double elapsed, double bpm, double barQuarters)
	{
		beats += elapsed * bpm / 60.0;
		bar = barQuarters;
		amounts.clear();
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			const auto slots = settingsOf(m);
			for (int s = 0; s < LFOS_PER_MODULE; ++s)
			{
				const auto &p = slots[static_cast<std::size_t>(s)];
				auto &phase = phases[at(m, s)];
				phase = p.syncToBpm ? beats / lfoSyncQuarterNotes(p.syncDivision, p.triplet, bar) : phase + elapsed * p.rate;
				phase -= std::floor(phase);
			}
			LfoRouting routing(slots);
			routing.advance(slots, oscillators[static_cast<std::size_t>(m)], elapsed, beats, bpm);
			for (int target = LfoNone + 1; target < LFO_TARGET_COUNT; ++target)
				if (routing.active(target))
					amounts[ParameterRegistry::modulePrefix(m) + ParameterRegistry::lfoTargetSuffix(target)] =
						SWING * static_cast<float>(std::clamp(routing.amount(target), -1.0, 1.0));
		}
	}

	std::optional<float> GesturePreview::amount(const juce::String &parameterId) const
	{
		const auto found = amounts.find(parameterId.toStdString());
		return found != amounts.end() ? std::optional<float>(found->second) : std::nullopt;
	}

	double GesturePreview::wave(int shape, double phase)
	{
		const double turn = 2.0 * PI * phase, sine = std::sin(turn);
		switch (shape)
		{
		case WaveTriangle: return 2.0 / PI * std::asin(sine);
		case WaveSaw: return 2.0 * phase - 1.0;
		case WaveSquare: return std::tanh(9.0 * sine);
		// Drawn as an example of their kind: what they give next is chance.
		case WaveChaos: return 0.5 * sine + 0.3 * std::sin(3.0 * turn + 1.0) + 0.2 * std::sin(5.0 * turn);
		case WaveSmoothHold: return 0.7 * sine + 0.3 * std::sin(2.0 * turn + 0.8);
		default: return sine;
		}
	}
}

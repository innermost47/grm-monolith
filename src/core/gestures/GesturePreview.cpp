// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/gestures/GesturePreview.h"
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "core/modules/ModulePower.hpp"
#include "core/modules/ParameterRegistry.h"

namespace instrument
{
	GesturePreview::GesturePreview(juce::AudioProcessorValueTreeState &state)
	{
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			const auto module = ParameterRegistry::modulePrefix(m);
			powers[static_cast<std::size_t>(m)] = state.getRawParameterValue(module + power::ID);
			bodies[static_cast<std::size_t>(m)] = state.getRawParameterValue(module + "geom");
			for (int target = LfoNone + 1; target < LFO_TARGET_COUNT; ++target)
				ids[static_cast<std::size_t>(m)][static_cast<std::size_t>(target)] = module + ParameterRegistry::lfoTargetSuffix(target);
			for (int s = 0; s < LFOS_PER_MODULE; ++s)
			{
				const auto prefix = ParameterRegistry::lfoPrefix(module, s);
				const auto read = [&](const std::string &id) { return state.getRawParameterValue(prefix + id); };
				auto &source = sources[at(m, s)];
				source = {read("lfo_wave"), read("lfo_rate"), read("lfo_depth"), read("lfo_sync"), read("lfo_sync_division"), read(LFO_TRIPLET_ID), {}};
				for (int r = 0; r < gestures::ROUTES; ++r)
					source.routes[static_cast<std::size_t>(r)] = {read(gestures::routeId(gestures::MODULE_ID, r)), read(gestures::routeId(gestures::TARGET_ID, r)),
																  read(gestures::routeId(gestures::AMOUNT_ID, r))};
			}
		}
		player.reset();
	}

	LfoParams GesturePreview::settings(int module, int slot) const
	{
		const auto &source = sources[at(module, slot)];
		LfoParams p;
		p.wave = static_cast<int>(std::lround(source.wave->load()));
		p.rate = source.rate->load();
		p.depth = source.depth->load();
		p.syncToBpm = source.sync->load() >= 0.5f;
		p.syncDivision = static_cast<int>(std::lround(source.division->load()));
		p.triplet = source.triplet->load() >= 0.5f;
		p.barQuarters = bar;
		for (std::size_t r = 0; r < p.routes.size(); ++r)
			p.routes[r] = {gestures::moduleOf(static_cast<int>(std::lround(source.routes[r].module->load())), module),
						   static_cast<int>(std::lround(source.routes[r].target->load())), source.routes[r].amount->load()};
		return p;
	}

	GestureRouting::Gestures GesturePreview::all() const
	{
		GestureRouting::Gestures gestures;
		for (int m = 0; m < NUM_MODULES; ++m)
			for (int s = 0; s < LFOS_PER_MODULE; ++s)
				gestures[at(m, s)] = settings(m, s);
		return gestures;
	}

	void GesturePreview::advance(double elapsed, double bpm, double barQuarters)
	{
		beats += elapsed * bpm / 60.0;
		bar = barQuarters;
		const auto gestures = all();
		for (std::size_t g = 0; g < gestures.size(); ++g)
		{
			const auto &p = gestures[g];
			auto &phase = phases[g];
			phase = p.syncToBpm ? beats / lfoSyncQuarterNotes(p.syncDivision, p.triplet, bar) : phase + elapsed * p.rate;
			phase -= std::floor(phase);
		}
		for (std::size_t m = 0; m < on.size(); ++m)
			on[m] = power::soundingBody(powers[m]->load(), static_cast<int>(std::lround(bodies[m]->load()))) != GEOM_OFF;
		const auto plan = GestureRouting(gestures).plan(on);
		player.advance(plan, [&](int gesture) -> const LfoParams & { return gestures[static_cast<std::size_t>(gesture)]; }, elapsed, beats, bpm, bar);

		amounts.clear();
		const auto moved = [this](int module, int target, const GesturePlan::Source &source)
		{
			if (const auto now = player.given(source))
				amounts[ids[static_cast<std::size_t>(module)][static_cast<std::size_t>(target)]] = SWING * static_cast<float>(std::clamp(*now, -1.0, 1.0));
		};
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			moved(m, LfoDistance, plan.distance[static_cast<std::size_t>(m)]);
			for (int k = 0; k < plan.moved[static_cast<std::size_t>(m)]; ++k)
			{
				const auto &knob = plan.knobs[static_cast<std::size_t>(m)][static_cast<std::size_t>(k)];
				moved(m, knob.target, knob.source);
			}
			for (int s = 0; s < LFOS_PER_MODULE; ++s)
			{
				moved(m, LfoRateBase + s, plan.pace[at(m, s)]);
				moved(m, LfoDepthBase + s, plan.reach[at(m, s)]);
			}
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

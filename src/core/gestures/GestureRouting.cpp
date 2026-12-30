// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/gestures/GestureRouting.h"

namespace instrument
{
	GestureRouting::GestureRouting(const Gestures &gestures)
	{
		for (int g = 0; g < GesturePlan::GESTURES; ++g)
			for (const auto &route : gestures[static_cast<std::size_t>(g)].routes)
			{
				if (route.target == LfoNone || !available(g, route.module, route.target))
					continue;
				auto &source = sources[static_cast<std::size_t>(route.module)][static_cast<std::size_t>(route.target)];
				if (source.gesture >= 0)
					continue; // twice the same knob
				source = {g, route.amount};
				aims[static_cast<std::size_t>(g)] = true;
			}
	}

	bool GestureRouting::available(int gesture, int module, int target) const
	{
		if (target == LfoNone)
			return true;
		if (module < 0 || module >= NUM_MODULES || target < 0 || target >= LFO_TARGET_COUNT)
			return false;
		if (const int owner = sourceOf(module, target).gesture; owner >= 0 && owner != gesture)
			return false;
		return target == LfoDistance || target < LfoRateBase || !follows(gesture, GesturePlan::indexOf(module, (target - LfoRateBase) % LFOS_PER_MODULE));
	}

	// What is accepted never makes a circle, so the way back up ends.
	bool GestureRouting::follows(int gesture, int leader) const
	{
		if (gesture == leader)
			return true;
		for (const auto *source : {&paceOf(gesture), &reachOf(gesture)})
			if (source->gesture >= 0 && follows(source->gesture, leader))
				return true;
		return false;
	}

	GesturePlan GestureRouting::plan(const std::array<bool, NUM_MODULES> &on) const
	{
		GesturePlan plan;
		const auto runs = [&](int gesture) { return gesture >= 0 && on[static_cast<std::size_t>(gesture / LFOS_PER_MODULE)]; };
		std::array<bool, GesturePlan::GESTURES> placed{};
		const auto place = [&](const auto &self, int gesture) -> void
		{
			auto &done = placed[static_cast<std::size_t>(gesture)];
			if (done)
				return;
			done = true;
			for (const auto &[source, input] : {std::pair{&paceOf(gesture), &plan.pace}, {&reachOf(gesture), &plan.reach}})
				if (runs(source->gesture))
				{
					self(self, source->gesture);
					(*input)[static_cast<std::size_t>(gesture)] = *source;
				}
			plan.order[static_cast<std::size_t>(plan.count++)] = gesture;
		};
		for (int g = 0; g < GesturePlan::GESTURES; ++g)
			if (aims[static_cast<std::size_t>(g)] && runs(g))
				place(place, g);
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			const auto i = static_cast<std::size_t>(m);
			if (runs(sourceOf(m, LfoDistance).gesture))
			{
				plan.movingPlaces |= 1u << m;
				plan.distance[i] = sourceOf(m, LfoDistance);
				if (runs(sourceOf(m, LfoPan).gesture))
					plan.pan[i] = sourceOf(m, LfoPan);
			}
			for (int t = LfoNone + 1; t < LfoRateBase; ++t)
				if (const auto &source = sourceOf(m, t); runs(source.gesture))
					plan.knobs[static_cast<std::size_t>(m)][static_cast<std::size_t>(plan.moved[static_cast<std::size_t>(m)]++)] = {t, source};
		}
		return plan;
	}
}

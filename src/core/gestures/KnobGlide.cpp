// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/gestures/KnobGlide.h"
#include <cmath>
#include "core/gestures/GestureTargets.h"

namespace instrument
{
	namespace
	{
		constexpr double TIME_CONSTANT = 0.012;		 // s, twice over: about the pace at which the solver answers
		constexpr double MATTER_TIME_CONSTANT = 0.02; // s, twice over: from a skin to steel, a pitch may fall by two octaves
		constexpr float ARRIVED = 2e-5f;		 // of the travel
		constexpr double SAME_MATTER = 1e-4;	 // of what is left to go, in logarithm

		float shareOf(double seconds, double constant) { return static_cast<float>(1.0 - std::exp(-seconds / constant)); }
		void follow(float &at, float to, float share) { at = std::abs(to - at) < ARRIVED ? to : at + share * (to - at); }

		// From one matter to another by equal ratios.
		void melt(double &at, double to, double share)
		{
			const double left = at > 0.0 && to > 0.0 ? std::log(to / at) : 0.0;
			at = std::abs(left) < SAME_MATTER ? to : at * std::exp(share * left);
		}
		void melt(Matter &at, const Matter &to, double share)
		{
			melt(at.density, to.density, share);
			melt(at.young, to.young, share);
			melt(at.poisson, to.poisson, share);
		}
	}

	KnobGlide::KnobGlide()
	{
		GestureTargets::value(LfoPitch, 0.0f); // the table of the knobs is built here, never on the audio thread
	}

	KnobGlide::Travels KnobGlide::read(const BodyModuleParams &settings)
	{
		Travels travels{};
		for (int t = LfoNone + 1; t < LfoRateBase; ++t)
			if (GestureTargets::isKnob(t))
				travels[static_cast<std::size_t>(t)] = GestureTargets::read(t, settings);
		return travels;
	}

	bool KnobGlide::land(const BodyModuleParams &settings)
	{
		const auto before = now;
		const auto was = matter;
		now = lead = goal = read(settings);
		matter = matterLead = matterGoal = matterOf(settings);
		moving = false;
		return before != now || was != matter;
	}

	void KnobGlide::aim(const BodyModuleParams &settings)
	{
		goal = read(settings);
		matterGoal = matterOf(settings);
		moving = now != goal || lead != goal || matter != matterGoal || matterLead != matterGoal;
	}

	bool KnobGlide::advance(double seconds)
	{
		if (!moving)
			return false;
		const float share = shareOf(seconds, TIME_CONSTANT);
		bool body = false;
		moving = false;
		for (int t = LfoNone + 1; t < LfoRateBase; ++t)
		{
			const auto i = static_cast<std::size_t>(t);
			if (now[i] == goal[i] && lead[i] == goal[i])
				continue;
			body |= GestureTargets::shapesBody(t);
			follow(lead[i], goal[i], share);
			follow(now[i], lead[i], share);
			moving |= now[i] != goal[i] || lead[i] != goal[i];
		}
		if (matter != matterGoal || matterLead != matterGoal)
		{
			const double melting = shareOf(seconds, MATTER_TIME_CONSTANT);
			melt(matterLead, matterGoal, melting);
			melt(matter, matterLead, melting);
			moving |= matter != matterGoal || matterLead != matterGoal;
			body = true;
		}
		return body;
	}

	void KnobGlide::apply(BodyModuleParams &params) const
	{
		if (!moving)
			return;
		for (int t = LfoNone + 1; t < LfoRateBase; ++t)
			if (const auto i = static_cast<std::size_t>(t); now[i] != goal[i])
				GestureTargets::write(t, now[i], params);
		params.density = matter.density;
		params.young = matter.young;
		params.poisson = matter.poisson;
	}
}

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "models/bodies/BodyModuleParams.hpp"
#include "models/gestures/LfoTarget.hpp"
#include "models/bodies/Matter.hpp"

namespace instrument
{
	// The knobs of a module as a sounding voice plays them: the solver answers a hand by steps, the voice goes from one to the
	// next in a few milliseconds, its matter too. The organs of a mouth move by themselves (Articulators).
	class KnobGlide
	{
	public:
		KnobGlide();
		bool land(const BodyModuleParams &settings); // at once: a new stroke starts from what the knobs say. True if they were on their way
		void aim(const BodyModuleParams &settings);
		bool advance(double seconds);				 // true when the body has to be set up again
		void apply(BodyModuleParams &params) const; // the knobs on their way; the others are left as they are

	private:
		using Travels = std::array<float, LfoRateBase>;
		static Travels read(const BodyModuleParams &settings);
		static Matter matterOf(const BodyModuleParams &settings) { return {settings.density, settings.young, settings.poisson}; }
		// What is heard follows `lead`, which follows the goal: it sets off as gently as it arrives.
		Travels now{}, lead{}, goal{};
		Matter matter, matterLead, matterGoal;
		bool moving = false;
	};
}

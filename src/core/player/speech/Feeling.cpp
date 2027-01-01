// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/speech/Feeling.h"
#include <algorithm>
#include <cmath>

namespace instrument
{
	namespace
	{
		// Calm and tender voices are low, breathy and straight; stirred ones push, press their folds and swing wider (Scherer, Sundberg et al., Computer
		// Speech and Language 29, 2015; Patel et al. 2010). Which way each organ goes is theirs; how far are estimates, to be judged by the ear.
		constexpr double CALM_BREATH = 0.12, CALM_GAP = 0.9, CALM_LEAK = 7e-7, CALM_JAW = -0.04, CALM_LARYNX = -0.08, CALM_VIBRATO = -0.5;
		constexpr double STIRRED_EFFORT = 0.75, STIRRED_GAP = -0.6, STIRRED_JAW = 0.12, STIRRED_LARYNX = 0.10, STIRRED_VIBRATO = 0.5, STIRRED_UNLIKE = 0.03;
		// From there on the throat closes over the folds: its rim beats, loose and in no order (Sakakibara et al. 2004). It takes more breath, and folds
		// that are not pressed together.
		constexpr double GROWLS = 0.72, GROWL_BREATH = 0.5, GROWL_GAP = 0.9, GROWL_UNLIKE = 0.08, GROWL_HZ = 50.0, GROWL_FAR = 1.2e-3, GROWL_NEAR = -1.5e-4;
		double stepped(double x) { return 0.01 * std::round(100.0 * x); } // an organ is told again only when it is worth it: flesh slides between two orders
		double eased(double x) { return x * x * (3.0 - 2.0 * x); }
	}

	FeltBody Feeling::of(double stirred)
	{
		const double a = std::clamp(stirred, 0.0, 1.0), calm = std::max(0.0, 1.0 - a / PLAIN), roused = std::max(0.0, (a - PLAIN) / (1.0 - PLAIN));
		const double growl = eased(std::clamp((a - GROWLS) / (1.0 - GROWLS), 0.0, 1.0));
		FeltBody body;
		body.effort = STIRRED_EFFORT * roused;
		body.breath = 1.0 - CALM_BREATH * calm + GROWL_BREATH * growl;
		body.gap = std::exp(CALM_GAP * calm + STIRRED_GAP * roused * (1.0 - growl) + GROWL_GAP * growl);
		body.leak = CALM_LEAK * calm;
		body.unlike = STIRRED_UNLIKE * roused * roused + GROWL_UNLIKE * growl;
		if (growl > 0.0)
		{
			body.rim = GROWL_HZ;
			body.rimmed = GROWL_FAR + growl * (GROWL_NEAR - GROWL_FAR);
		}
		body.jaw = stepped(CALM_JAW * calm + STIRRED_JAW * roused);
		body.larynx = stepped(CALM_LARYNX * calm + STIRRED_LARYNX * roused);
		body.vibrato = 1.0 + CALM_VIBRATO * calm + STIRRED_VIBRATO * roused * (1.0 - growl);
		return body;
	}
}

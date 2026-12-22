// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/HeadAirways.h"
#include "core/player/MouthAnatomy.hpp"

namespace instrument
{
	namespace
	{
		constexpr double SHUT = 1e-8; // m^2, under which the soft palate holds
	}

	void HeadAirways::reset()
	{
		mouth.reset();
		nose.reset();
		through = coming = push = 0.0;
	}

	void HeadAirways::tune(const AirwayModes &oral, const AirwayModes &nasal, double opening, double sampleRate)
	{
		mouth.tune(oral, sampleRate);
		if (open != (opening > SHUT))
		{
			open = !open;
			nose.reset();
			through = push = 0.0;
		}
		if (!open)
			return;
		nose.tune(nasal, sampleRate);
		mass = 2.0 * sampleRate * anatomy::AIR_DENSITY * anatomy::VELAR_LENGTH / opening;
		share = mouth.crossImpedance() / (mouth.sideImpedance() + nose.impedance() + mass);
	}

	double HeadAirways::pressure()
	{
		const double glottis = mouth.pressure();
		if (!open)
			return glottis;
		// Trapezoidal rule on the mass in the door, both rooms answering its flow at once.
		coming = (mouth.sidePressure() - nose.pressure() + push + mass * through) / (mouth.sideImpedance() + nose.impedance() + mass);
		return glottis - mouth.crossImpedance() * coming;
	}

	void HeadAirways::advance(double flow)
	{
		if (!open)
		{
			mouth.advance(flow);
			return;
		}
		const double next = coming + share * flow;
		push = mass * (next - through) - push;
		through = next;
		mouth.advance(flow, through);
		nose.advance(through);
	}
}

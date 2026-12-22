// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/HeadAirways.h"
#include <algorithm>
#include <cmath>
#include "core/player/MouthAnatomy.hpp"
#include "core/player/SingerAirways.h"

namespace instrument
{
	namespace
	{
		constexpr double SHUT = 1e-8; // m^2, under which the soft palate holds
		constexpr double SEALED = 1e6; // Pa.s/m^3: air held harder than that by the lips goes through the nose, or nowhere
		constexpr double jet(double area) { return 0.5 * anatomy::AIR_DENSITY / (area * area); }
	}

	void HeadAirways::reset()
	{
		mouth.reset();
		nose.reset();
		through = coming = push = out = 0.0;
	}

	void HeadAirways::tune(const AirwayModes &oral, int person, double opening, double sampleRate)
	{
		mouth.tune(oral, sampleRate);
		lipLoss = jet(oral.end);
		if (open != (opening > SHUT))
		{
			open = !open;
			nose.reset();
			through = push = 0.0;
		}
		if (!open)
			return;
		nose.tune(person, sampleRate);
		mass = 2.0 * sampleRate * anatomy::AIR_DENSITY * anatomy::VELAR_LENGTH / opening;
		loss = jet(opening) + jet(SingerAirways::get().nostrils(person));
	}

	double HeadAirways::pressure()
	{
		const double glottis = mouth.pressure();
		lips = std::min(SEALED, lipLoss * std::abs(out));
		if (!open)
			return glottis;
		// Trapezoidal rule on the mass in the door, both rooms answering its flow at once.
		resistance = loss * std::abs(through);
		const double all = mouth.sideImpedance() + nose.impedance() + mass + resistance + lips;
		coming = (mouth.sidePressure() - nose.pressure() + push + mass * through) / all;
		share = (mouth.crossImpedance() + lips) / all;
		return glottis - (mouth.crossImpedance() + lips) * coming;
	}

	void HeadAirways::advance(double flow)
	{
		if (!open)
		{
			mouth.advance(flow);
			out = flow;
			return;
		}
		const double next = coming + share * flow;
		push = mass * (next - through) - push;
		through = next;
		out = flow - through;
		mouth.advance(flow, through);
		nose.advance(through);
	}
}

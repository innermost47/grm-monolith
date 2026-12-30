// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/voice/VocalFolds.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	namespace
	{
		constexpr double CONTACT_HARDENING = 5e6; // 1/m^2, cubic part of the springs in contact (Story & Titze 1995)
		constexpr double BODY_DAMPING = 0.1;	  // of critical
		constexpr double ARCH = 2.0 / PI;		  // mean height of an arch, over its middle
	}

	void VocalFolds::reset() { lower = upper = body = {}; }

	// The edge runs in a straight line from x + rest in front to 2 gap further at the back. Tethered, it is an arch that x
	// lifts in the middle: pressed together, it clears the other from there outwards.
	double VocalFolds::openingAt(double x) const
	{
		if (held.tethered)
		{
			const double pressed = -rest;
			if (pressed <= 0.0)
				return 2.0 * held.length * std::max(0.0, rest + ARCH * x);
			if (x <= pressed)
				return 0.0;
			return 2.0 * ARCH * held.length * (std::sqrt(x * x - pressed * pressed) - pressed * std::acos(pressed / x));
		}
		x += rest;
		const double back = x + 2.0 * gap;
		if (x >= 0.0)
			return held.length * (x + back);
		return back <= 0.0 ? 0.0 : held.length * back * back / (back - x);
	}

	// Mean depth of the part that touches, and how much of the length it is.
	double VocalFolds::contactAt(double x, double &share) const
	{
		if (held.tethered)
		{
			const double pressed = -rest;
			if (pressed <= 0.0 || x <= pressed)
			{
				const double depth = ARCH * x - pressed;
				share = depth < 0.0 ? 1.0 : 0.0;
				return std::min(depth, 0.0);
			}
			const double clear = std::acos(pressed / x);
			share = 1.0 - ARCH * clear;
			return ARCH * x * (1.0 - std::sin(clear)) - pressed * share;
		}
		x += rest;
		const double back = x + 2.0 * gap;
		share = x >= 0.0 ? 0.0 : back <= 0.0 ? 1.0 : -x / (back - x);
		return back <= 0.0 && x < 0.0 ? 0.5 * (x + back) : 0.5 * x * share;
	}

	double VocalFolds::area() const { return std::min(openingAt(lower.x), openingAt(upper.x)); }

	void VocalFolds::move(double under, double above, double tension, double dt)
	{
		const double open = openingAt(lower.x), openAbove = openingAt(upper.x);
		// The air speeds up through the narrowing and leaves as a jet, which keeps the pressure it had there.
		double onLower = under, onUpper = above;
		if (open <= 0.0)
		{
			onLower = 0.5 * under;
			onUpper = openAbove > 0.0 ? above : 0.0;
		}
		else if (openAbove <= 0.0)
			onUpper = 0.0;
		else
		{
			const double narrowing = std::min(open, openAbove) / open;
			onLower = under - (under - above) * narrowing * narrowing;
		}
		const double k1 = held.lowerSpring * tension, k2 = held.upperSpring * tension, k = held.bodySpring * tension;
		const auto pull = [this](double spring, double x) { return spring * x * (1.0 + held.hardening * x * x); };
		const auto damp = [](double ratio, double mass, double spring) { return 2.0 * ratio * std::sqrt(mass * spring); };
		const auto cover = [&](const Mass &m, const Mass &other, double mass, double spring, double ratio, double pressure, double height)
		{
			double share;
			const double pressed = contactAt(m.x, share);
			const double held1 = pull(spring, m.x - body.x) + damp(ratio, mass, spring) * (m.v - body.v);
			return std::pair{held1, pressure * held.length * height - held1 - held.link * tension * (m.x - other.x)
				- held.contact * spring * pressed * (1.0 + CONTACT_HARDENING * pressed * pressed) - damp(held.contactDamping, mass, spring) * share * m.v};
		};
		const auto [lowerHold, lowerForce] = cover(lower, upper, held.lowerMass, k1, held.lowerDamping, onLower, held.lowerHeight);
		const auto [upperHold, upperForce] = cover(upper, lower, held.upperMass, k2, held.upperDamping, onUpper, held.height - held.lowerHeight);
		const double bodyForce = lowerHold + upperHold - pull(k, body.x) - damp(BODY_DAMPING, held.bodyMass, k) * body.v;
		const auto step = [dt](Mass &m, double force, double mass)
		{
			m.v += dt * force / mass;
			m.x += dt * m.v;
		};
		step(lower, lowerForce, held.lowerMass);
		step(upper, upperForce, held.upperMass);
		step(body, bodyForce, held.bodyMass);
	}
}

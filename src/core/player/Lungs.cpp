// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/Lungs.h"
#include <algorithm>
#include "core/player/BreathConstants.hpp"

namespace instrument
{
	void Lungs::fill(const Physique &physique, double share, double sampleRate)
	{
		dt = 1.0 / sampleRate;
		capacity = physique.vitalCapacity;
		volume = share * capacity;
		weak = physique.strength[0];
		strong = physique.strength[1];
		wanted = pressure = 0.0;
		breathingIn = false;
	}

	void Lungs::aim(double target)
	{
		wanted = target;
		if (pressure == 0.0)
			pressure = target;
	}

	void Lungs::hurry() { breathingIn = breathingIn && air() < breath::ENOUGH; }

	// In a straight line between the two volumes measured, and down to nothing with the last tenth: empty lungs are those
	// that no effort empties further.
	double Lungs::strongest() const
	{
		const double share = std::max(0.0, air());
		return share < 0.1 ? weak * share / 0.1 : weak + (strong - weak) * (share - 0.1) / 0.8;
	}

	double Lungs::push(bool ready)
	{
		double target = wanted;
		if (habit != EndlessBreath)
		{
			const double held = std::min(wanted, breath::SUSTAINED * strongest());
			const bool circular = habit == CircularBreath;
			if (!breathingIn)
			{
				breathingIn = circular ? air() < breath::SNIFF_UNDER : held < breath::GIVES_UP * wanted;
				cheeks = breath::CHEEKS;
			}
			else
				breathingIn = circular ? cheeks > 0.0 : air() < breath::CATCH;
			target = !breathingIn ? (ready ? held : 0.0) : circular ? breath::CHEEK_PUSH * wanted : -breath::INTAKE;
		}
		else
			breathingIn = false;
		pressure += dt / breath::PUSH_SECONDS * (target - pressure);
		return pressure;
	}

	void Lungs::spend(double flow)
	{
		if (sniffing())
		{
			cheeks -= flow * dt;
			flow = -breath::NOSE_FLOW;
		}
		if (habit != EndlessBreath)
			volume = std::clamp(volume - flow * dt, 0.0, capacity);
	}

	void Lungs::rest()
	{
		breathingIn = false;
		pressure = 0.0;
		if (air() < breath::FULL)
			volume += breath::REST_FLOW * dt;
	}
}

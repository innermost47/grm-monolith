// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/TarabStrings.h"
#include <cmath>
#include "core/topologies/StringTopology.h"
#include "core/ResonatorBank.h"

namespace instrument
{
	void TarabStrings::reset()
	{
		output = 0.0;
		for (int i = 0; i < tarab::CAPACITY; ++i)
			for (int k = 0; k < counts[i]; ++k)
			{
				auto &m = modes[i * MODES_PER_MODULE + k];
				m.x = m.v = 0.0;
			}
		moving = false;
	}

	void TarabStrings::configure(const TarabPlan &design, double sampleRate)
	{
		const bool sameRate = sampleRate == rate;
		if (sameRate && design.wires == plan.wires && design.loss == plan.loss && design.tilt == plan.tilt && design.pickup == plan.pickup)
			return;
		stiffness = 0.0;
		for (int i = 0; i < tarab::CAPACITY; ++i)
		{
			const auto *wire = design.wires[i];
			const bool retain = sameRate && wire == plan.wires[i];
			counts[i] = 0;
			if (!wire)
				continue;
			const double gain = ResonatorBank::gainForMass(wire->mass) / (std::sqrt(wire->mass) * design.count);
			for (int n = 1; n <= MODES_PER_MODULE; ++n)
			{
				const double hz = StringTopology::partial(wire->hz, wire->dispersion, n);
				if (hz >= MODE_NYQUIST_RATIO * sampleRate)
					break;
				const double sigma = PI * hz * design.loss * std::pow(hz / wire->hz, design.tilt) + MODE_BASE_DAMPING;
				const double radius = std::exp(-sigma / sampleRate);
				const double angle = 2.0 * PI * hz / sampleRate;
				const int index = i * MODES_PER_MODULE + counts[i]++;
				auto &m = modes[index];
				pickups[index] = gain * StringTopology::shape(n, design.pickup);
				m.cosine = radius * std::cos(angle);
				m.sine = radius * std::sin(angle);
				m.port = (n % 2 ? wire->port : -wire->port) * (n * wire->hz / hz);
				stiffness += m.port * m.port;
				if (!retain)
					m.x = m.v = 0.0;
			}
		}
		plan = design;
		rate = sampleRate;
		output = 0.0;
		if (!enabled())
			moving = false;
	}

	void TarabStrings::advance(double &force, double &weight)
	{
		output = 0.0;
		weight += stiffness;
		if (moving)
			for (int i = 0; i < tarab::CAPACITY; ++i)
				for (int k = 0; k < counts[i]; ++k)
				{
					const int index = i * MODES_PER_MODULE + k;
					force += modes[index].advance();
					output += pickups[index] * modes[index].v;
				}
	}

	void TarabStrings::move(double distance)
	{
		if (distance == 0.0)
			return;
		moving = true;
		for (int i = 0; i < tarab::CAPACITY; ++i)
			for (int k = 0; k < counts[i]; ++k)
				modes[i * MODES_PER_MODULE + k].move(distance);
	}

	double TarabStrings::energy() const
	{
		double total = 0.0;
		for (int i = 0; i < tarab::CAPACITY; ++i)
			for (int k = 0; k < counts[i]; ++k)
				total += modes[i * MODES_PER_MODULE + k].energy();
		return total;
	}
}

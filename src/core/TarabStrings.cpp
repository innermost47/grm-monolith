// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/TarabStrings.h"
#include <cmath>
#include <limits>
#include <optional>
#include "core/topologies/StringTopology.h"
#include "core/ResonatorBank.h"

namespace instrument
{
	void TarabStrings::reset()
	{
		nextRow = -1;
		output = 0.0;
		for (auto &nail : nails)
			nail.stop();
		for (int i = 0; i < tarab::CAPACITY; ++i)
			for (int k = 0; k < counts[i]; ++k)
			{
				auto &m = modes[i * MODES_PER_MODULE + k];
				m.x = m.v = 0.0;
			}
		moving = false;
	}

	void TarabStrings::pluck(int key, double velocity)
	{
		if (!plan.handles(key) || velocity <= 0.0)
			return;
		if (plan.sweepKey(key))
			startSweep(key == tarab::FORWARD_KEY ? 1 : -1, velocity);
		else
			touch(key - tarab::FIRST_KEY, velocity);
	}

	void TarabStrings::startSweep(int direction, double velocity)
	{
		step = direction;
		sweepVelocity = velocity * plan.sweepShare;
		gapSamples = rate / plan.rates.speed(velocity);
		elapsed = 0;
		nextRow = step > 0 ? 0 : tarab::CAPACITY - 1;
		seekWire();
		firstRow = nextRow;
	}

	void TarabStrings::advanceSweep()
	{
		// Round from the initial contact, preserving travel across muted rows.
		// Log-domain roundoff must not move exact half-sample ties earlier.
		const double offset = std::abs(nextRow - firstRow) * gapSamples;
		if (elapsed++ < std::lround(offset + offset * 8 * std::numeric_limits<double>::epsilon()))
			return;
		touch(nextRow, sweepVelocity);
		nextRow += step;
		seekWire();
	}

	void TarabStrings::seekWire()
	{
		while (nextRow >= 0 && nextRow < tarab::CAPACITY && !plan.wires[nextRow])
			nextRow += step;
		if (nextRow >= tarab::CAPACITY)
			nextRow = -1;
	}

	void TarabStrings::touch(int i, double velocity)
	{
		if (!plan.wires[i])
			return;
		ExcitationContext contact;
		contact.sampleRate = rate;
		contact.frequency = plan.wires[i]->hz * plan.tune[i];
		contact.pick = plan.nail;
		contact.velocity = velocity;
		// Independent little-finger input. The nail law sets separation time.
		contact.force = DEFAULT_STRIKE_FORCE;
		contact.hardness = DEFAULT_HARDNESS;
		nails[i].noteOn(contact);
		moving = true;
	}

	void TarabStrings::configure(const TarabPlan &design, double sampleRate)
	{
		const bool sameRate = sampleRate == rate;
		if (!sameRate || design.wires != plan.wires || design.rates.slow == 0.0)
			nextRow = -1;
		plan.rates = design.rates;
		plan.sweepShare = design.sweepShare;
		if (sameRate && design.play == plan.play && design.position == plan.position && design.nail.width == plan.nail.width &&
			design.wires == plan.wires && design.tune == plan.tune && design.loss == plan.loss && design.tilt == plan.tilt && design.ownLoss == plan.ownLoss && design.pickup == plan.pickup)
			return;
		stiffness = 0.0;
		for (int i = 0; i < tarab::CAPACITY; ++i)
		{
			const auto wire = design.wires[i] ? std::optional(design.wires[i]->tuned(design.tune[i])) : std::nullopt;
			const bool retain = sameRate && design.wires[i] == plan.wires[i];
			if (!retain || design.nail.width == 0.0)
				nails[i].stop();
			counts[i] = 0;
			if (!wire)
				continue;
			const double gain = ResonatorBank::gainForMass(wire->mass) / (std::sqrt(wire->mass) * design.count);
			for (int n = 1; n <= MODES_PER_MODULE; ++n)
			{
				const double hz = StringTopology::partial(wire->hz, wire->dispersion, n);
				if (hz >= MODE_NYQUIST_RATIO * sampleRate)
					break;
				const double slope = std::pow(hz / wire->hz, design.tilt);
				const double sigma = design.ownLoss ? wire->loss.rate(hz) * slope * design.loss / DEFAULT_BODY_LOSS
													: PI * hz * design.loss * slope + MODE_BASE_DAMPING;
				const double radius = std::exp(-sigma / sampleRate);
				const double angle = 2.0 * PI * hz / sampleRate;
				const int index = i * MODES_PER_MODULE + counts[i]++;
				auto &m = modes[index];
				if (design.nail.width > 0.0)
					drives[index] = StringTopology::contactShape(n, design.position, design.nail.width / wire->length)
						/ (sampleRate * std::sqrt(wire->mass));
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
		if (nextRow >= 0)
			advanceSweep();
		if (moving)
			for (int i = 0; i < tarab::CAPACITY; ++i)
			{
				const double push = nails[i].next({});
				for (int k = 0; k < counts[i]; ++k)
				{
					const int index = i * MODES_PER_MODULE + k;
					// The mass-normalised mode receives the nail impulse before bridge exchange.
					if (push != 0.0)
						modes[index].v += push * drives[index];
					force += modes[index].advance();
					output += pickups[index] * modes[index].v;
				}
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

	void TarabStrings::shine(ModuleLight &light, const SoundPath &path) const
	{
		if (!moving)
			return;
		for (int i = 0; i < tarab::CAPACITY; ++i)
		{
			double whole = 0.0;
			for (int k = 0; k < counts[i]; ++k)
			{
				const auto &m = modes[i * MODES_PER_MODULE + k];
				const double hz = std::atan2(m.sine, m.cosine) * rate / (2.0 * PI), swing = std::hypot(m.x, m.v);
				if (const double power = path.power(hz, pickups[i * MODES_PER_MODULE + k] * swing, m.port * swing); power > 0.0)
				{
					light.add(hz, power, k);
					whole += power;
				}
			}
			light.strings.sympathetic[static_cast<std::size_t>(i)].add(whole, 1.0);
		}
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

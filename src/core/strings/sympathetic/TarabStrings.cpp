// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/strings/sympathetic/TarabStrings.h"
#include <cmath>
#include <limits>
#include "core/bodies/topologies/StringTopology.h"
#include "core/bodies/ResonatorBank.h"

namespace instrument
{
	void TarabStrings::reset()
	{
		nextRow = -1;
		output = 0.0;
		for (auto &nail : nails)
			nail.stop();
		for (int i = 0; i < tarab::CAPACITY; ++i)
			modes.still(i * MODES_PER_MODULE, counts[i]);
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
		contact.frequency = plan.wires[i]->hz * pegs[i];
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
		const auto was = plan.wires;
		plan = design;
		rate = sampleRate;
		output = 0.0;
		turning = false;
		for (int i = 0; i < tarab::CAPACITY; ++i)
		{
			const bool retain = sameRate && design.wires[i] == was[i];
			if (!retain || design.nail.width == 0.0)
				nails[i].stop();
			if (!retain || !moving)
				pegs[i] = design.tune[i];
			turning |= pegs[i] != design.tune[i];
			string(i, retain);
		}
		if (!enabled())
			moving = false;
	}

	void TarabStrings::string(int i, bool rings)
	{
		const int had = rings ? counts[i] : 0;
		counts[i] = 0;
		weights[i] = 0.0;
		if (!plan.wires[i])
			return;
		const auto wire = plan.wires[i]->tuned(pegs[i]);
		const double gain = ResonatorBank::gainForMass(wire.mass) / (std::sqrt(wire.mass) * plan.count);
		for (int n = 1; n <= MODES_PER_MODULE; ++n)
		{
			const double hz = StringTopology::partial(wire.hz, wire.dispersion, n);
			if (hz >= MODE_NYQUIST_RATIO * rate)
				break;
			const double slope = std::pow(hz / wire.hz, plan.tilt);
			const double sigma = plan.ownLoss ? wire.loss.rate(hz) * slope * plan.loss / DEFAULT_BODY_LOSS
											  : PI * hz * plan.loss * slope + MODE_BASE_DAMPING;
			const double radius = std::exp(-sigma / rate);
			const double angle = 2.0 * PI * hz / rate;
			const int index = i * MODES_PER_MODULE + counts[i]++;
			if (plan.nail.width > 0.0)
				drives[index] = StringTopology::contactShape(n, plan.position, plan.nail.width / wire.length)
					/ (rate * std::sqrt(wire.mass));
			pickups[index] = gain * StringTopology::shape(n, plan.pickup);
			const double port = (n % 2 ? wire.port : -wire.port) * (n * wire.hz / hz);
			modes.set(index, radius * std::cos(angle), radius * std::sin(angle), port);
			weights[i] += port * port;
			if (counts[i] > had)
				modes.still(index, 1);
		}
	}

	bool TarabStrings::replaces(const TarabPlan &design) const
	{
		if (!moving)
			return false;
		for (int i = 0; i < tarab::CAPACITY; ++i)
			if (plan.wires[i] && design.wires[i] != plan.wires[i])
				return true;
		return false;
	}

	void TarabStrings::still(const TarabPlan &design, double left)
	{
		for (int i = 0; i < tarab::CAPACITY; ++i)
			if (design.wires[i] != plan.wires[i])
				modes.soften(i * MODES_PER_MODULE, counts[i], left);
	}

	// A peg takes a moment to turn: the wire goes on ringing, and slides.
	void TarabStrings::turnPegs()
	{
		constexpr int STEP = 32;				 // samples
		constexpr double SLOW = 0.012, THERE = 1e-5; // s; of a ratio
		if (--untilTurn > 0)
			return;
		untilTurn = STEP;
		turning = false;
		const double share = 1.0 - std::exp(-STEP / (SLOW * rate));
		for (int i = 0; i < tarab::CAPACITY; ++i)
		{
			const double left = plan.tune[i] - pegs[i];
			if (left == 0.0)
				continue;
			pegs[i] = std::abs(left) < THERE ? plan.tune[i] : pegs[i] + share * left;
			turning |= pegs[i] != plan.tune[i];
			string(i, true);
		}
	}

	void TarabStrings::advance(double &force, double &weight)
	{
		output = 0.0;
		if (turning)
			turnPegs();
		for (const double one : weights)
			weight += one;
		if (nextRow >= 0)
			advanceSweep();
		if (moving)
			for (int i = 0; i < tarab::CAPACITY; ++i)
			{
				const double push = nails[i].next({});
				const int from = i * MODES_PER_MODULE;
				// The mass-normalised mode receives the nail impulse before bridge exchange.
				if (push != 0.0)
					modes.kick(from, counts[i], drives.get() + from, push);
				force += modes.advance(from, counts[i], pickups.get() + from, output);
			}
	}

	void TarabStrings::move(double distance)
	{
		if (distance == 0.0)
			return;
		moving = true;
		for (int i = 0; i < tarab::CAPACITY; ++i)
			modes.move(i * MODES_PER_MODULE, counts[i], distance);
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
				const int index = i * MODES_PER_MODULE + k;
				const double hz = std::atan2(modes.sine(index), modes.cosine(index)) * rate / (2.0 * PI), swing = std::hypot(modes.x(index), modes.v(index));
				if (const double power = path.power(hz, pickups[index] * swing, modes.port(index) * swing); power > 0.0)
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
			total += modes.energy(i * MODES_PER_MODULE, counts[i]);
		return total;
	}
}

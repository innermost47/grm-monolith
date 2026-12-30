// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/strings/bridge/SharedBridge.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include "core/bodies/ResonatorBank.h"

namespace instrument
{
	namespace
	{
		constexpr double SLIDE_SECONDS = 0.03; // PICKUP_SMOOTHING has settled well before
	}

	void SharedBridge::reset()
	{
		radiated = 0.0;
		std::fill(std::begin(displacement), std::end(displacement), 0.0);
		std::fill(std::begin(velocity), std::end(velocity), 0.0);
		connected = 0;
	}

	void SharedBridge::soften(double by)
	{
		for (int k = 0; k < count; ++k)
		{
			displacement[k] *= by;
			velocity[k] *= by;
		}
	}

	void SharedBridge::configure(const Soundboard *design, double sampleRate)
	{
		const bool same = design == model && dt == 1.0 / sampleRate;
		if (same && (!model || (std::equal(frequency, frequency + model->count, model->frequency) && std::equal(loss, loss + model->count, model->loss) &&
								(sliding > 0 || (count == model->count && std::equal(port, port + count, model->port) && std::equal(gain, gain + count, model->pressure))))))
			return;
		model = design;
		dt = 1.0 / sampleRate;
		if (!same)
		{
			reset();
			sliding = 0;
			count = 0;
			mobility = 0.0;
		}
		if (model)
			tune();
	}

	void SharedBridge::tune()
	{
		const bool ringing = count > 0;
		for (int k = 0; k < model->count; ++k)
		{
			const double angle = 2.0 * PI * model->frequency[k] * dt;
			const double radius = std::exp(-model->loss[k] * dt);
			cosineTo[k] = radius * std::cos(angle);
			sineTo[k] = radius * std::sin(angle);
			frequency[k] = model->frequency[k];
			loss[k] = model->loss[k];
			if (k < count)
				continue;
			cosine[k] = cosineTo[k];
			sine[k] = sineTo[k];
			port[k] = gain[k] = displacement[k] = velocity[k] = 0.0;
		}
		count = std::max(count, model->count); // those the new body has not go on fading until the slide ends
		if (ringing)
			sliding = static_cast<int>(SLIDE_SECONDS / dt);
		else
			land();
	}

	void SharedBridge::land()
	{
		sliding = 0;
		if (!model)
			return;
		for (int k = model->count; k < count; ++k)
			displacement[k] = velocity[k] = port[k] = gain[k] = 0.0;
		count = model->count;
		std::copy_n(cosineTo, count, cosine);
		std::copy_n(sineTo, count, sine);
		std::copy_n(model->port, count, port);
		std::copy_n(model->pressure, count, gain);
		mobility = 0.0;
		for (int k = 0; k < count; ++k)
			mobility += port[k] * port[k];
	}

	// What a body sends is the acceleration of its modes: a pitch that jumped would be heard as a crackle. Between two turns
	// that lose energy, any turn on the straight line loses some too.
	void SharedBridge::slide()
	{
		if (--sliding == 0)
			return land();
		mobility = 0.0;
		const auto move = [](double &now, double to) { now += PICKUP_SMOOTHING * (to - now); };
		for (int k = 0; k < count; ++k)
		{
			const bool stays = k < model->count;
			if (stays)
			{
				move(cosine[k], cosineTo[k]);
				move(sine[k], sineTo[k]);
			}
			move(port[k], stays ? model->port[k] : 0.0);
			move(gain[k], stays ? model->pressure[k] : 0.0);
			mobility += port[k] * port[k];
		}
	}

	void SharedBridge::connect(ResonatorBank &bank)
	{
		if (bank.bridgeWeight() > 0.0 && connected < static_cast<int>(std::size(ports)))
			ports[connected++] = &bank;
	}

	void SharedBridge::tick(FreeStrings *strings, bool lifted, TarabStrings *tarab)
	{
		if (!model)
		{
			connected = 0;
			return;
		}
		if (sliding > 0)
			slide();
		// What the strings struck the bridge with while they were wrapping on it, over the last sample.
		double push = 0.0;
		for (int i = 0; i < connected; ++i)
			push += ports[i]->takeBridgePush();
		double speed = 0.0, pressureDelta = 0.0, pressurePort = 0.0;
		for (int k = 0; k < count; ++k)
		{
			const double old = displacement[k], previousSpeed = velocity[k];
			const double pushed = push != 0.0 ? velocity[k] + port[k] * push : velocity[k];
			displacement[k] = cosine[k] * old + sine[k] * pushed;
			velocity[k] = cosine[k] * pushed - sine[k] * old;
			speed += port[k] * velocity[k];
			pressureDelta += gain[k] * (velocity[k] - previousSpeed);
			pressurePort += gain[k] * port[k];
		}
		radiated = pressureDelta / dt;
		if (connected == 0 && !strings && !tarab)
			return;
		double force = 0.0, stiffness = 0.0;
		if (strings)
			strings->advance(lifted, force, stiffness);
		if (tarab)
			tarab->advance(force, stiffness);
		for (int i = 0; i < connected; ++i)
		{
			force += ports[i]->bridgeForce();
			stiffness += ports[i]->bridgeWeight();
		}
		// Implicit midpoint for the skew-symmetric junction. This exchanges
		// energy exactly in normalized coordinates, without a delayed feedback loop.
		const double half = dt * 0.5;
		const double midSpeed = (speed + half * mobility * force) / (1.0 + half * half * mobility * stiffness);
		const double impulse = dt * (force - half * stiffness * midSpeed);
		for (int k = 0; k < count; ++k)
			velocity[k] += port[k] * impulse;
		radiated += pressurePort * impulse / dt;
		for (int i = 0; i < connected; ++i)
			ports[i]->moveBridge(dt * midSpeed);
		if (strings)
			strings->move(dt * midSpeed);
		if (tarab)
			tarab->move(dt * midSpeed);
		connected = 0;
	}

	double SharedBridge::energy() const
	{
		double sum = 0.0;
		for (int k = 0; k < count; ++k)
			sum += displacement[k] * displacement[k] + velocity[k] * velocity[k];
		return 0.5 * sum;
	}
}

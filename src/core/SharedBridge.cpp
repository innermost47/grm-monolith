// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/SharedBridge.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include "core/ResonatorBank.h"

namespace instrument
{
	void SharedBridge::reset()
	{
		radiated = 0.0;
		std::fill(std::begin(displacement), std::end(displacement), 0.0);
		std::fill(std::begin(velocity), std::end(velocity), 0.0);
		count = 0;
	}

	void SharedBridge::configure(const Soundboard *design, double sampleRate)
	{
		if (design == model && dt == 1.0 / sampleRate)
			return;
		reset();
		model = design;
		dt = 1.0 / sampleRate;
		mobility = 0.0;
		if (!model)
			return;
		for (int k = 0; k < model->count; ++k)
		{
			const double angle = 2.0 * PI * model->frequency[k] * dt;
			const double radius = std::exp(-model->loss[k] * dt);
			cosine[k] = radius * std::cos(angle);
			sine[k] = radius * std::sin(angle);
			mobility += model->port[k] * model->port[k];
		}
	}

	void SharedBridge::connect(ResonatorBank &bank)
	{
		if (bank.bridgeWeight() > 0.0 && count < static_cast<int>(std::size(ports)))
			ports[count++] = &bank;
	}

	void SharedBridge::tick(FreeStrings *strings, bool lifted, TarabStrings *tarab)
	{
		if (!model)
		{
			count = 0;
			return;
		}
		double speed = 0.0, pressureDelta = 0.0, pressurePort = 0.0;
		for (int k = 0; k < model->count; ++k)
		{
			const double old = displacement[k], previousSpeed = velocity[k];
			displacement[k] = cosine[k] * old + sine[k] * velocity[k];
			velocity[k] = cosine[k] * velocity[k] - sine[k] * old;
			speed += model->port[k] * velocity[k];
			const double gain = model->pressure[k];
			pressureDelta += gain * (velocity[k] - previousSpeed);
			pressurePort += gain * model->port[k];
		}
		radiated = pressureDelta / dt;
		if (count == 0 && !strings && !tarab)
			return;
		double force = 0.0, stiffness = 0.0;
		if (strings)
			strings->advance(lifted, force, stiffness);
		if (tarab)
			tarab->advance(force, stiffness);
		for (int i = 0; i < count; ++i)
		{
			force += ports[i]->bridgeForce();
			stiffness += ports[i]->bridgeWeight();
		}
		// Implicit midpoint for the skew-symmetric junction. This exchanges
		// energy exactly in normalized coordinates, without a delayed feedback loop.
		const double half = dt * 0.5;
		const double midSpeed = (speed + half * mobility * force) / (1.0 + half * half * mobility * stiffness);
		const double impulse = dt * (force - half * stiffness * midSpeed);
		for (int k = 0; k < model->count; ++k)
			velocity[k] += model->port[k] * impulse;
		radiated += pressurePort * impulse / dt;
		for (int i = 0; i < count; ++i)
			ports[i]->moveBridge(dt * midSpeed);
		if (strings)
			strings->move(dt * midSpeed);
		if (tarab)
			tarab->move(dt * midSpeed);
		count = 0;
	}

	double SharedBridge::energy() const
	{
		double sum = 0.0;
		if (model)
			for (int k = 0; k < model->count; ++k)
				sum += displacement[k] * displacement[k] + velocity[k] * velocity[k];
		return 0.5 * sum;
	}
}

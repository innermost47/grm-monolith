// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/FreeStrings.h"
#include <algorithm>
#include <cmath>
#include "core/ResonatorBank.h"
#include "core/SoundboardConstants.hpp"

namespace instrument
{
	void FreeStrings::reset()
	{
		occupied.reset();
		first = piano::KEY_COUNT;
		for (int i = 0; i < offset.back(); ++i)
			modes[i].x = modes[i].v = 0.0;
	}

	void FreeStrings::configure(const PianoString *keys, double sampleRate, double amount)
	{
		if (keys == scale && dt == 1.0 / sampleRate && amount == strength)
			return;
		reset();
		scale = keys;
		dt = 1.0 / sampleRate;
		strength = amount;
		offset.fill(0);
		if (!scale)
			return;
		int count = 0;
		for (int k = 0; k < piano::KEY_COUNT; ++k)
		{
			const auto &wire = scale[k];
			const auto &response = wire.response;
			const double port = std::sqrt(2.0 * strength * response.strings * response.sharedDecay / piano::BRIDGE_MOBILITY);
			for (int n = 1; count < damper::PASSIVE_CAPACITY; ++n)
			{
				const double hz = n * wire.firstHz * std::sqrt((1.0 + n * n * wire.inharmonicity) / (1.0 + wire.inharmonicity));
				if (hz >= std::min(board::LIMIT_HZ, MODE_NYQUIST_RATIO * sampleRate))
					break;
				const double loss = response.decay - response.sharedDecay + n * n * response.quadraticDecay;
				const double radius = std::exp(-dt * loss);
				const double angle = 2.0 * PI * hz * dt;
				modes[count++] = {radius * std::cos(angle), radius * std::sin(angle), n % 2 ? port : -port};
			}
			offset[k + 1] = count;
		}
	}

	void FreeStrings::occupy(ResonatorBank &bank)
	{
		const int key = bank.pianoKey();
		if (!scale || key < 0 || key >= piano::KEY_COUNT)
			return;
		occupied.set(key);
		// Transfer normalized motion once, before the next direct strike.
		for (int i = offset[key]; i < offset[key + 1]; ++i)
		{
			auto &mode = modes[i];
			if (mode.x != 0.0 || mode.v != 0.0)
			{
				bank.acceptMotion(i - offset[key], mode.x, mode.v, dt);
				mode.x = mode.v = 0.0;
			}
		}
	}

	void FreeStrings::advance(bool lifted, double &force, double &weight)
	{
		if (!scale)
			return;
		const int start = lifted ? 0 : damper::LAST_DAMPED + 1 - piano::FIRST_NOTE;
		for (int i = offset[first]; i < offset[start]; ++i)
			modes[i].x = modes[i].v = 0.0;
		first = start;
		for (int k = first; k < piano::KEY_COUNT; ++k)
		{
			if (occupied[k])
				continue;
			for (int i = offset[k]; i < offset[k + 1]; ++i)
			{
				auto &m = modes[i];
				const double old = m.x;
				m.x = m.cosine * old + m.sine * m.v;
				m.v = m.cosine * m.v - m.sine * old;
				force += m.port * m.x;
				weight += m.port * m.port;
			}
		}
	}

	void FreeStrings::move(double distance)
	{
		for (int k = first; k < piano::KEY_COUNT; ++k)
			if (!occupied[k])
				for (int i = offset[k]; i < offset[k + 1]; ++i)
					modes[i].x -= modes[i].port * distance;
		occupied.reset();
	}

	double FreeStrings::energy() const
	{
		double sum = 0.0;
		for (int i = 0; i < offset.back(); ++i)
			sum += modes[i].x * modes[i].x + modes[i].v * modes[i].v;
		return sum * 0.5;
	}
}

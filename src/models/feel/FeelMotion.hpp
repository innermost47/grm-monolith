// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <atomic>
#include "core/feel/FeelConstants.hpp"

namespace instrument
{
	// Signed travel for the next excitation. Only the readings cross threads.
	struct FeelMotion
	{
		double force = 0.0, hardness = 0.0;
		std::atomic<float> playedForce{-1.0f}, playedHardness{-1.0f};
		int quietForce = 0, quietHardness = 0;

		void clear()
		{
			force = hardness = 0.0;
			quietForce = quietHardness = 0;
			playedForce.store(-1.0f, std::memory_order_relaxed);
			playedHardness.store(-1.0f, std::memory_order_relaxed);
		}

		void aim(double strength, double contact)
		{
			// Control phases can differ. A written contact may leave only force moving.
			const auto expire = [](int &quiet, double amount, std::atomic<float> &reading)
			{
				if (amount == 0.0 || ++quiet >= 2)
				{
					reading.store(-1.0f, std::memory_order_relaxed);
					quiet = 0;
				}
			};
			force = strength;
			hardness = contact;
			expire(quietForce, force, playedForce);
			expire(quietHardness, hardness, playedHardness);
		}

		// A soft hand can use all the room below the anchor. On the way
		// up, avoid catapulting a low force across its logarithmic range.
		static void move(double &value, double low, double high, double pull, std::atomic<float> *reading)
		{
			const double rise = low > 0.0 ? std::min(value, high - value) : high - value;
			const double room = pull < 0.0 ? value - low : rise;
			const double next = pull == 0.0 ? value : std::clamp(value + pull * room, low, high);
			if (reading)
				reading->store(static_cast<float>(next), std::memory_order_relaxed);
			value = next;
		}
	};
}

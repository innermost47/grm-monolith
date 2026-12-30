// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "core/feel/SerpentConstants.hpp"

namespace instrument
{
	// The free part of a line painted with Animate, as the body of a snake held by its two ends. The strokes give it vigour: it swims wider and
	// faster, and tires without them. Its head is the later pin, where the music goes. What it does there runs down to the tail from joint to
	// joint, against the playhead, so that the ear always meets the wave and never travels along with it.
	// A lamprey keeps the shape of its wave at any speed, 0.72 of its length, and beats faster as it swims harder (J. Exp. Biol. 143, 559).
	class Serpent
	{
	public:
		void reset()
		{
			vigour = turn = 0.0;
			width.fill(0.0);
			show();
		}

		void feed(double force) { vigour += (1.0 - vigour) * std::clamp(serpent::APPETITE * force, 0.0, 1.0); }

		// beats: how much of the song went by. calm: beats that its vigour lasts.
		void step(double beats, double calm)
		{
			if (vigour <= 0.0 && width.front() <= 0.0)
				return;
			vigour *= std::exp(-beats / calm);
			turn += beats * (serpent::SLOW + (serpent::QUICK - serpent::SLOW) * vigour);
			turn -= std::floor(turn);
			// From the tail up: each joint reads the one before it as it was.
			const double pull = 1.0 - std::exp(-beats * JOINTS / serpent::SPREAD);
			for (std::size_t i = 0; i < JOINTS; ++i)
				width[i] += pull * (width[i + 1] - width[i]);
			width[JOINTS] = vigour;
			if (std::max(vigour, *std::max_element(width.begin(), width.end())) < ASLEEP)
			{
				vigour = 0.0;
				width.fill(0.0);
			}
			show();
		}

		// How wide it may be at a share of its length: nothing at the pins, thick nearly everywhere else.
		static double body(double share)
		{
			const double aside = 2.0 * std::clamp(share, 0.0, 1.0) - 1.0;
			return 1.0 - aside * aside * aside * aside;
		}

		// Semitones, at a share of its length. Any thread.
		double motion(double share) const
		{
			if (!(share > 0.0 && share < 1.0))
				return 0.0;
			const double at = share * JOINTS;
			const auto i = std::min(JOINTS - 1, static_cast<std::size_t>(at));
			const double a = seen[i].load(std::memory_order_relaxed);
			return a + (at - static_cast<double>(i)) * (seen[i + 1].load(std::memory_order_relaxed) - a);
		}
		bool stirs() const
		{
			return std::any_of(seen.begin(), seen.end(), [](const auto &x) { return std::abs(x.load(std::memory_order_relaxed)) > serpent::SEEN; });
		}

	private:
		static constexpr std::size_t JOINTS = 48;
		static constexpr double ASLEEP = 1.0e-3;
		void show()
		{
			for (std::size_t i = 0; i <= JOINTS; ++i)
			{
				const double share = static_cast<double>(i) / JOINTS, wave = std::sin(2.0 * PI * (turn - serpent::COILS * (1.0 - share)));
				seen[i].store(static_cast<float>(serpent::REACH * body(share) * width[i] * wave), std::memory_order_relaxed);
			}
		}
		double vigour = 0.0, turn = 0.0; // 0 asleep to 1; share of an undulation
		std::array<double, JOINTS + 1> width{};
		std::array<std::atomic<float>, JOINTS + 1> seen{};
	};
}

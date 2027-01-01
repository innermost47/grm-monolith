// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstdint>
#include <vector>
#include "core/dice/SeededChance.hpp"

namespace instrument
{
	// One throw after another, the same ones for the same seed.
	class Luck
	{
	public:
		explicit Luck(std::uint32_t seed) : chance{seed} {}
		double next() { return chance(asked++, 0); } // 0 to 1
		bool falls(double share) { return next() < share; }
		std::size_t below(std::size_t count) { return static_cast<std::size_t>(next() * static_cast<double>(count)); }
		template <class T> const T &one(const std::vector<T> &all) { return all[below(all.size())]; }

		// The first ones come back the most, as words and sounds do in any language (Zipf's law, as Mandelbrot shifts it).
		template <class T> const T &early(const std::vector<T> &all)
		{
			double sum = 0.0;
			for (std::size_t i = 0; i < all.size(); ++i)
				sum += weight(i);
			double left = next() * sum;
			for (std::size_t i = 0; i + 1 < all.size(); ++i)
				if ((left -= weight(i)) < 0.0)
					return all[i];
			return all.back();
		}

	private:
		static constexpr double SHIFT = 1.5; // with few sounds, the first must not be all that is heard (estimate)
		static double weight(std::size_t rank) { return 1.0 / (static_cast<double>(rank) + SHIFT); }
		SeededChance chance;
		int asked = 0;
	};
}

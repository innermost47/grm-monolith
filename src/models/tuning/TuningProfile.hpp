// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <cmath>
#include <string>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	// A scale under its name: how far each of the twelve degrees above its tonic sits from equal temperament.
	struct TuningProfile
	{
		static constexpr int ANY_TONIC = -1;
		static constexpr double SAME_COMMAS = 0.005; // a tenth of a cent: nobody hears it, a knob does not tell it

		std::string name;	   // in the list
		std::string shortName; // on a button
		std::string family;	   // the list groups them
		int tonic = ANY_TONIC; // the one it is usually played on, 0 for C
		std::array<double, OCTAVE_SEMITONES> commas{};

		bool sameAs(const TuningProfile &other) const
		{
			for (std::size_t i = 0; i < commas.size(); ++i)
				if (std::abs(commas[i] - other.commas[i]) > SAME_COMMAS)
					return false;
			return true;
		}
	};
}

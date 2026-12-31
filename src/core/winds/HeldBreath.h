// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include "core/engine/CoreConstants.hpp"
#include "core/winds/BreathHandConstants.hpp"

namespace instrument
{
	class TrackParts;

	// The breath in the hand of the artist, for a roll to write it down: of a breath controller, or of a modulation wheel where it blows.
	class HeldBreath
	{
	public:
		void blow(double blown, unsigned modules); // audio thread
		void turn(double wheel, unsigned modules, const TrackParts &parts);
		const std::atomic<float> &of(int module) const { return now[static_cast<std::size_t>(module)]; }
		HeldBreath();

	private:
		std::array<std::atomic<float>, NUM_MODULES> now;
	};
}

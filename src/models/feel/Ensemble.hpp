// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	// Who plays with whom, as the ensemble listens to itself.
	struct Ensemble
	{
		std::array<unsigned, SEQ_TRACKS + 1> hands{}; // of each track, those of its musician, one bit each
		unsigned listening = 0, drums = 0;			  // the tracks that follow, those that are percussions
		std::array<double, SEQ_TRACKS> shares{};	  // how open each track is to the rhythm of the others, 1 as a natural musician
		std::array<double, SEQ_TRACKS> energy{};	  // of each track, in odds of effort
		std::array<double, SEQ_TRACKS> answers{};	  // how willingly it answers a phrase that stops dead, 0 for one that cannot (FeelExchange)

		bool answersAlone(int track) const { const auto t = static_cast<std::size_t>(track); return (drums >> track & 1u) != 0 && shares[t] > 0.0 && answers[t] > 0.0; }
		bool owns(int track, int source) const { return source < SEQ_TRACKS && (hands[static_cast<std::size_t>(track)] >> source & 1u) != 0; }
	};
}

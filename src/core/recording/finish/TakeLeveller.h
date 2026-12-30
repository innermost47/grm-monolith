// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include "models/recording/TakeRecipe.hpp"

namespace instrument
{
	// Reads a whole take and says how loud it is, and which gain brings it where its polish wants it: as loud as before when it is only
	// evened out. What the ceiling holds back is measured too, so the reading is what will be heard.
	class TakeLeveller
	{
	public:
		using Going = std::function<bool()>; // false: nobody wants to know any more
		// When its levels are known, only its shape is looked for.
		static TakeLevels find(const TakeRecipe &recipe, const Going &going);

	private:
		static constexpr double MOST = 36.0, CLOSE = 0.05; // dB: of gain; from what is wanted
		static constexpr double LEAST = 0.2;			  // what a dB of gain still brings, under a ceiling that holds everything
		static constexpr int TRIES = 6;
	};
}

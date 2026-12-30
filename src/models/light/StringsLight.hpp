// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/strings/sympathetic/ChikariConstants.hpp"
#include "core/piano/PianoConstants.hpp"
#include "core/strings/StringSetConstants.hpp"
#include "core/strings/sympathetic/TarabConstants.hpp"
#include "models/light/StringLight.hpp"

namespace instrument
{
	// What each string of a module sounds: those its notes are played on, bass first, the open ones of its rhythm, and those
	// that only answer the others.
	struct StringsLight
	{
		std::array<StringLight, piano::KEY_COUNT> played{}; // the most strings an instrument has
		std::array<StringLight, chikari::COUNT> drones{};
		std::array<StringLight, tarab::CAPACITY> sympathetic{};

		void scale(float by)
		{
			const auto each = [by](auto &strings)
			{
				for (auto &string : strings)
				{
					string.power *= by;
					string.loudest *= by;
				}
			};
			each(played);
			each(drones);
			each(sympathetic);
		}
	};
}

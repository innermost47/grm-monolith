// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <cstddef>

namespace instrument
{
	// The ways to write a phrase: on the notes of a piano, one day on the fields of a hand pan or the strings of a guitar.
	// Kept with the session: new ones at the end.
	enum class RollKind { Piano, Count };
	inline constexpr int ROLL_KINDS = static_cast<int>(RollKind::Count);

	struct RollInfo
	{
		const char *name, *icon, *description;
	};

	inline constexpr std::array<RollInfo, static_cast<std::size_t>(ROLL_KINDS)> ROLLS{{
		{"Piano roll", "piano-keys.svg", "Each note on its key, along time, and a curve for every knob. It suits any instrument."},
	}};
}

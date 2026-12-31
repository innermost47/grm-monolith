// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <cstddef>

namespace instrument
{
	// What plays a track, and how it is written. One day the fields of a hand pan, the strings of a guitar.
	enum class RollKind { Steps, Piano, Drone, Strings, Paint, Flute, Voice, Count };
	inline constexpr int ROLL_KINDS = static_cast<int>(RollKind::Count);

	struct RollInfo
	{
		const char *name, *icon, *description, *id; // the last one is written in the files
	};

	inline constexpr std::array<RollInfo, static_cast<std::size_t>(ROLL_KINDS)> ROLLS{{
		{"Steps", "route-steps.svg", "One stroke a step, along the bars. For rhythms, and for figures that come back.", "steps"},
		{"Piano roll", "piano-keys.svg", "Each note on its key, along time, as long as it is held. It suits any instrument.", "piano"},
		{"Drone roll", "target-pitch.svg", "Draw each voice freely. Its bends follow the note. Add breath and gestures above it.", "drone"},
		{"Strings roll", "drone.svg", "Four open strings in turn, for ever. Pull each one in time and in force. For a tanpura.", "strings"},
		{"Paint roll", "phrase-pencil.svg", "Paint in the chosen scale and rhythm. Join notes with Legato or dab separate notes with Staccato.", "paint"},
		{"Flute roll", "keys-holes.svg", "The fingers, then the breath and the lips below them. It climbs an octave where a real pipe would. For a flute.", "flute"},
		{"Voice roll", "keys-mouth.svg", "Words on the notes: each one sings its syllable, and the mouth shows how. For a singer.", "voice"},
	}};
	inline constexpr const RollInfo &rollInfo(RollKind kind) { return ROLLS[static_cast<std::size_t>(kind)]; }
}

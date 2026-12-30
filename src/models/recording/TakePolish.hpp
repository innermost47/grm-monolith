// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>

namespace instrument
{
	// How loud a take is brought to be. Kept beside the take by its number: new ones at the end.
	enum class TakeLoudness { AsPlayed, Streaming, Soft, Broadcast, Count };

	struct LoudnessGoal
	{
		const char *name;
		double lufs; // for the whole take (ITU-R BS.1770)
	};
	inline constexpr std::array<LoudnessGoal, static_cast<std::size_t>(TakeLoudness::Count)> LOUDNESS_GOALS{{
		{"As played", 0.0},
		{"Streaming, -14 LUFS", -14.0},
		{"Soft, -16 LUFS", -16.0},
		{"Broadcast, -23 LUFS", -23.0},
	}};
	inline constexpr const LoudnessGoal &goalOf(TakeLoudness loudness) { return LOUDNESS_GOALS[static_cast<std::size_t>(loudness)]; }

	// The last touch on a take: how even it is made, and how loud.
	struct TakePolish
	{
		double compress = 0.0; // 0..1
		TakeLoudness loudness = TakeLoudness::AsPlayed;
		bool isNone() const { return compress <= 0.0 && loudness == TakeLoudness::AsPlayed; }
		bool operator==(const TakePolish &other) const { return compress == other.compress && loudness == other.loudness; }
	};
}

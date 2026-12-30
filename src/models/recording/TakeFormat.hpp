// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>

namespace instrument
{
	// How a take is written while it is played. Kept in the settings by its number: new ones at the end.
	enum class TakeFormat { Wav24, WavFloat, Flac24, Count };

	struct TakeFormatLook
	{
		const char *name, *extension;
		int bits;
		bool floating;
	};
	inline constexpr std::array<TakeFormatLook, static_cast<std::size_t>(TakeFormat::Count)> TAKE_FORMATS{{
		{"WAV, 24-bit", ".wav", 24, false},
		{"WAV, 32-bit float", ".wav", 32, true},
		{"FLAC, 24-bit", ".flac", 24, false},
	}};
	inline constexpr const TakeFormatLook &lookOf(TakeFormat format) { return TAKE_FORMATS[static_cast<std::size_t>(format)]; }
}

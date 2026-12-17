// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace grmtest
{
	constexpr int RENDER_BLOCK_SIZE = 256;
	constexpr int RENDER_CHANNELS = 2;
	constexpr double DEFAULT_SAMPLE_RATE = 48000.0;
	constexpr int LFO_SQUARE_WAVE = 3;

	// Maximum absolute sample difference accepted by the golden render comparison (~ -120 dBFS).
	constexpr float GOLDEN_TOLERANCE = 1.0e-6f;
}

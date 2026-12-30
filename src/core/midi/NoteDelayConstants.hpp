// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument::notedelay
{
	// How long after the key a module answers it.
	constexpr const char *TIME_ID = "note_delay"; // ms
	constexpr const char *SOFTER_ID = "note_delay_soft";
	constexpr float MAX_MS = 200.0f; // beyond, the ear hears an echo rather than a loose ensemble
}

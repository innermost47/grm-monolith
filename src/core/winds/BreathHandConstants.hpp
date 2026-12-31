// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument::breathhand
{
	// A wheel raised that far since the key was struck has the whole breath in hand. Under it, a wheel that is only brushed takes little of it.
	constexpr double GRASP = 0.25;
	constexpr double ASKED = 0.5; // of a breath controller, or of a written breath: the breath the note asks for
	constexpr double ARRIVED = 1e-4;
	constexpr double CALM = 0.4; // velocity a stroke comes down to when the wheel is brought back to its bottom (estimate, a quiet note)
}

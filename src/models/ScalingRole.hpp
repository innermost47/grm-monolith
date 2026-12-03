// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// How one dimension of a body changes from note to note (see DimensionScaling).
	enum class ScalingRole
	{
		Pinned, // keeps its knob value on every note
		Scaled, // follows its instrument family, within the family's measured spread
		Free	// gives whatever the body's law asks to play the note
	};
}

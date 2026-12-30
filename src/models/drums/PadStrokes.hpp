// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "models/drums/DrumPad.hpp"

namespace instrument
{
	// How many strokes each pad of a drum has received so far, whoever played them. It only grows: each view compares it with what it
	// last saw, and takes nothing from the others.
	using PadStrokes = std::array<unsigned, static_cast<std::size_t>(DRUM_PADS)>;
}

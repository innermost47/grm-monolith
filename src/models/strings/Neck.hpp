// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// What the hand that does not pluck finds along the strings of an instrument.
	enum class Neck
	{
		Open,	   // nothing: each string has its own note
		Frets,	   // a string is stopped on them, one after the other
		HighFrets, // high enough to pull the string sideways along one of them: it bends the note (MeendKind::Pull)
		Smooth,	   // no frets: a finger slides
		Pressed	   // each string has its own note, raised by pressing it beyond its bridge (MeendKind::Press)
	};
}

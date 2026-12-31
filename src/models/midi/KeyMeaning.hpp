// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// What the keys are to a module: the notes of its body or, on a head, the places it is struck at; on a flute, the holes of one
	// pipe, a pipe for each of them, or the harmonics of a pipe without holes;
	// to whoever sings words, a mouth.
	enum class KeyMeaning { Notes, Pads, Holes, Pipes, Harmonics, Mouth, Words };
}

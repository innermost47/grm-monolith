// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// How long the open strings of an instrument can be, and the highest note they take at that length: above it a wire is
	// shorter, for the same stress.
	struct WireScale
	{
		double length; // m
		int key;	   // MIDI
	};
}

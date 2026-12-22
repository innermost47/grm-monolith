// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// How often a held note is shaken again. On the tempo, `beats` is the transport counted in shakes: while it
	// moves the shakes land on it, and when it stands still they go on at the same rate.
	struct ShakeCadence
	{
		double hz = 6.0;
		double beats = 0.0;
		bool synced = false;
		bool once = false; // one gesture for each note, however long it is held
	};
}

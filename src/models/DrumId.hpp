// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Stable host values. Append new drums after the existing ones.
	enum DrumId
	{
		DrumFree,  // any head: the keys play notes
		DrumZones, // any head: the keys go from its centre to its rim
		DrumTabla, // the right-hand dayan
		DrumBayan,
		DrumDjembe,
		DrumDarbouka,
		DrumDaf,
		DrumCount
	};
}

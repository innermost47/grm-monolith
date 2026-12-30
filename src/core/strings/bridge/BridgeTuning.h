// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/BodyModuleParams.hpp"
#include "models/bodies/NoteMap.hpp"

namespace instrument
{
	// A string as heavy as that of a piano moves the bridge it stands on, whose body then pulls each of its partials away: by a
	// quarter tone on the skin of a sarod. Whoever strings that body turns every peg until its note sounds right there, by ear.
	class BridgeTuning
	{
	public:
		// Of every key of a piano that stands on another body than its table: not on the audio thread.
		static void solve(const BodyModuleParams &params, NoteMap &map);
	};
}

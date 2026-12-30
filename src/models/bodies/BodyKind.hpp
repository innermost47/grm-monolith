// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// The body the strings of a module stand on. Values are stored in sessions: append only, never reorder.
	enum BodyKind
	{
		BodyNone, // the bridge alone, as chosen with it (StringBridge)
		BodySitar,
		BodyTanpura,
		BodySarod,
		BodyGuitar,
		BodyGuzheng,
		BodyKindCount
	};
}

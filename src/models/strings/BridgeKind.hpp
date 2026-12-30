// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// The bridge put under the strings, whatever their body. Values are stored in sessions: append only, never reorder.
	enum BridgeKind
	{
		BridgeAsBuilt, // the one that comes with the body
		BridgeSitar,
		BridgeTanpura,
		BridgeSarod,
		BridgeGuitar,
		BridgeGuzheng,
		BridgeViolin,
		BridgePiano,
		BridgeKindCount
	};
}

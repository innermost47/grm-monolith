// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/strings/BridgeKind.hpp"

namespace instrument
{
	// What stays the same when a maker builds the same instrument larger or thinner, then the sizes it usually has.
	struct BodyShape
	{
		const char *name;
		double length; // of the free table along the strings, as a share of its free width
		double rim;	   // m of the table glued on the bowl, all round
		double wall;   // N.m per metre of rim and per radian: how firmly the bowl holds the table from turning there
		double braces; // how many times stiffer than its wood alone the braces glued under the table make it bend
		bool rolled;   // arched across the strings only, like a long box; domed both ways otherwise
		double bowl;   // volume of the bowl, as a share of free table x depth
		double seat;   // of its bridge, m from the middle of the free table towards the neck
		BridgeKind bridge;
		int wood;	   // or skin, of its table
		double width, thickness, arch, tension, depth, hole; // BodyDesign, as usually built
	};
}

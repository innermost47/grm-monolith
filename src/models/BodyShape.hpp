// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/BridgeShape.hpp"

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
		bool skin;	   // a stretched skin instead of a wooden table
		double bowl;   // volume of the bowl, as a share of free table x depth
		BridgeShape bridge;
		int wood;
		double width, thickness, arch, tension, depth, hole; // BodyDesign, as usually built
	};
}

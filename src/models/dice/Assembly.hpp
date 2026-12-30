// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/BodyKind.hpp"
#include "models/strings/BridgeKind.hpp"
#include "models/bodies/ExciterType.hpp"
#include "models/strings/StringSet.hpp"

namespace instrument
{
	// The parts a string instrument is assembled from, each as its menu gives it.
	struct Assembly
	{
		int strings = Sitar;	   // StringSet
		int matter = 0;			   // of the strings, 0 as built (courses::MATTER_ID)
		int body = BodySitar;	   // BodyKind
		int table = 0;			   // TableWoods
		int bridge = BridgeAsBuilt; // BridgeKind
		int exciter = ExciterPluck; // ExciterType
		int tool = 0;			   // pluck::Tool or hammer::Tool, of that exciter
		double place = 0.15;	   // where it sets the string going, along it from the bridge
		bool sympathy = false;	   // sympathetic strings under the others

		bool operator==(const Assembly &o) const
		{
			return strings == o.strings && matter == o.matter && body == o.body && table == o.table && bridge == o.bridge && exciter == o.exciter && tool == o.tool;
		}
	};
}

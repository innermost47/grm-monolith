// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/drums/JingleSet.hpp"
#include "models/engine/ModeBuffer.hpp"

namespace instrument
{
	// The modes of a set of jingles: a few partials for each bell, tagged with the bell they belong to.
	class JingleCluster
	{
	public:
		static const JingleSet *of(int jingles); // nullptr for a single bell
		static void write(const JingleSet &set, double f0, ModeBuffer &out);
	};
}

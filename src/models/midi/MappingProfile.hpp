// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>

namespace instrument
{
	// What every control moves, under a name.
	struct MappingProfile
	{
		std::string name, shortName, family;
		std::string content; // as a session has it
		std::string likeness; // the same without what only this computer knows

		bool sameAs(const MappingProfile &o) const { return likeness == o.likeness; }
	};
}

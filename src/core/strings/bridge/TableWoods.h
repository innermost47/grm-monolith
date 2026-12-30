// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include <vector>
#include "models/strings/TableWood.hpp"

namespace instrument
{
	// What the table of a string instrument is made of (sources in TableWoods.cpp).
	class TableWoods
	{
	public:
		// Values are stored in sessions: append only, never reorder.
		enum Id
		{
			Tun,
			Teak,
			Spruce,
			RedCedar,
			Paulownia,
			Goatskin,
			Snakeskin,
			Count
		};
		static const TableWood &get(int id);
		static std::vector<std::string> names();
	};
}

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include <vector>
#include "models/bodies/MaterialId.hpp"
#include "models/bodies/MaterialProperties.hpp"

namespace instrument
{
	// Published elastic properties of every material a body can be made of (sources in MaterialLibrary.cpp).
	class MaterialLibrary
	{
	public:
		static const MaterialProperties &get(int materialId);
		static std::vector<std::string> names();
	};
}

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/Soundboard.hpp"

namespace instrument
{
	class SoundboardSolver
	{
	public:
		static const Soundboard &reference();
	};
}

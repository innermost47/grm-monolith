// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/LfoParams.hpp"

namespace instrument
{
	class LfoGenerator
	{
	public:
		void reset();
		double tick(const LfoParams &params, double dt);

	private:
		double phase = 0.0;
		double chaosVal = 0.0;
	};
}

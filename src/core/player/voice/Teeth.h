// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/winds/AirwayShape.hpp"

namespace instrument
{
	// Two rows of teeth in a mouth, the lower one on the jaw.
	class Teeth
	{
	public:
		static void put(AirwayShape &mouth, double smaller, double jaw); // than a man's, what passes between them; jaw: 0..1, as in MouthGesture
		static double struck(double jaw); // 0..1, how much of a jet meets them
	};
}

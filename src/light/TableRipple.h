// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/strings/TableRelief.hpp"
#include "light/LightBoard.h"

namespace instrument::light
{
	// The table of a body moving under its strings: each partial that sounds makes it swing in the shape that the solved modes
	// give it at that pitch. Only the pace is slowed down, for the eye.
	class TableRipple
	{
	public:
		// `figure`: nullptr when there is no table to see.
		void follow(const TableFigure *figure, const LightBoard::Module &light, double time);
		const TableRelief &relief() const { return now; }

	private:
		TableRelief now;
	};
}

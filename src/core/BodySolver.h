// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include "models/BodyDesign.hpp"
#include "models/BridgeMotion.hpp"
#include "models/Soundboard.hpp"
#include "models/TableFigure.hpp"
#include "models/TablePlate.hpp"

namespace instrument
{
	// From a piece of lutherie (its sizes, its wood, where the bridge stands) to the modes the strings lean on: how much the
	// bridge moves each, how fast it dies, and the pressure it sends to somebody sitting in front of it.
	class BodySolver
	{
	public:
		// Throws std::domain_error when a relation is left unsolved. The last bodies built are kept: turning a knob of the
		// string, or going back to a pattern, does not build them again. Never on the audio thread.
		static Soundboard solve(const BodyDesign &design);
		// How its table moves, for whoever draws it: nothing until solve() has built it.
		static std::shared_ptr<const TableFigure> figure(const BodyDesign &design);
		// The table alone, before the bridge stands on it.
		static TablePlate plate(const BodyDesign &design);
		static BridgeMotion bridge(const BodyDesign &design);

	private:
		struct Built
		{
			Soundboard board;
			std::shared_ptr<const TableFigure> figure;
		};
		class Workshop;
		static Workshop &workshop();
		static Built build(const BodyDesign &design);
	};
}

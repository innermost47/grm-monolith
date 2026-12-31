// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/rolls/BreathMark.hpp"

namespace instrument
{
	// The operations on the breaths of a phrase. They never lie on each other: two that touch are one.
	class BreathMarks
	{
	public:
		using List = std::vector<BreathMark>;
		static constexpr double LEAST = 1.0 / 32.0; // quarters
		static constexpr double USUAL = 0.4;		// s, a breath caught between two phrases (estimate)

		static void arrange(List &marks);
		static const BreathMark *at(const List &marks, double position); // nullptr: nobody breathes in there
		static double nextChange(const List &marks, double position);	 // the next moment one begins or ends, or infinity
		static void erase(List &marks, double from, double to);			 // those that begin there
		static List from(List &marks, double edge);					 // takes away those that begin past it, and gives them
		static List copy(const List &marks, double from, double to);	 // their parts in there, from its start
		static void paste(List &marks, const List &others, double at, double end);
		static void shift(List &marks, double from, double to, double quarters);
	};
}

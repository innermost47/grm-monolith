// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/pages/StringCourseMenu.h"
#include <cmath>
#include "core/modules/ParameterRegistry.h"
#include "core/strings/StringSetConstants.hpp"
#include "core/strings/StringSetSolver.h"
#include "core/tuning/Tuning.h"

StringCourseMenu::StringCourseMenu(UiContext &context, int module)
	: ParamMenu(context, juce::String(instrument::ParameterRegistry::modulePrefix(module)) + "string_course", ui::moduleColour(module)) {}

void StringCourseMenu::setLayout(int stringSet)
{
	using namespace instrument;
	const auto set = static_cast<StringSet>(stringSet);
	const int strings = StringSetSolver::count(set);
	nameOf = [set, strings](int choice) -> juce::String
	{
		if (choice == 0)
			return strings == 0 ? "One for each note" : courses::pressedLayout(set) ? "Presses the string below" : courses::openLayout(set) ? "Nearest open string" : "Shortest stop";
		if (choice > strings)
			return {};
		const double hz = StringSetSolver::wire(set, choice - 1).hz;
		return "String " + juce::String(choice) + ", " + (set == WireHarp ? juce::String(hz, 0) + " Hz" : juce::String(Tuning::noteName(static_cast<int>(std::lround(Tuning::noteOf(hz))))));
	};
	setCount(strings + 1);
	setEnabled(strings > 0);
}

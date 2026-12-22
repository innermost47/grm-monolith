// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <cmath>
#include "../core/StringSetSolver.h"
#include "../core/Tuning.h"
#include "../core/StringSetConstants.hpp"

// Automatic or a fixed wire. The host keeps all pin numbers across layout
// changes, including when a shorter set temporarily falls back to automatic.
class StringCourseMenu final : public juce::ComboBox
{
public:
	StringCourseMenu(juce::AudioProcessorValueTreeState &state, const juce::String &prefix)
		: layout(*state.getParameter(prefix + "string_set"), [this](float value)
			{ rebuild(static_cast<instrument::StringSet>(std::lround(value))); }),
		  course(*state.getParameter(prefix + "string_course"), [this](float value)
			{ selection = static_cast<int>(std::lround(value)); refresh(); })
	{
		setName("String number");
		onChange = [this]
		{
			if (getSelectedId() > 0)
				course.setValueAsCompleteGesture(static_cast<float>(getSelectedId() - 1));
		};
		layout.sendInitialUpdate();
		course.sendInitialUpdate();
	}

private:
	void refresh()
	{
		setSelectedId(selection < getNumItems() ? selection + 1 : 1, juce::dontSendNotification);
	}

	void rebuild(instrument::StringSet set)
	{
		using namespace instrument;
		clear(juce::dontSendNotification);
		const int count = StringSetSolver::count(set);
		setEnabled(count > 0);
		addItem(count == 0 ? "Standard note map" : courses::pressedLayout(set) ? "Automatic - press the string below" : courses::openLayout(set) ? "Automatic - nearest open string" : "Automatic - shortest stop", 1);
		for (int i = 0; i < count; ++i)
		{
			const auto ref = StringSetSolver::wire(set, i);
			const int key = static_cast<int>(std::lround(Tuning::noteOf(ref.hz)));
			const auto pitch = set == WireHarp ? juce::String(ref.hz, 0) + " Hz"
				: juce::String(Tuning::noteName(key)) + " (MIDI " + juce::String(key) + ")";
			addItem("String " + juce::String(i + 1) + "   /   " + pitch, i + 2);
		}
		refresh();
	}

	int selection = 0;
	juce::ParameterAttachment layout, course;
};

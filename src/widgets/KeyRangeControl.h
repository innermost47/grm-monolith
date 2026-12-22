// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "PitchMenu.hpp"
#include "../core/KeyRangeConstants.hpp"
#include "../models/ui.hpp"

// The keys that play a module and the octave they sound, on one row.
class KeyRangeControl final : public juce::Component
{
public:
	KeyRangeControl(juce::AudioProcessorValueTreeState &state, const juce::String &prefix)
	{
		using namespace instrument;
		const auto fill = [&](juce::ComboBox &menu, const char *suffix, const juce::String &tip)
		{
			const auto &parameter = *state.getParameter(prefix + suffix);
			menu.setName(parameter.getName(128));
			menu.setTooltip(tip);
			addAndMakeVisible(menu);
			return parameter.getAllValueStrings();
		};
		pitchMenu::addPitches(low, 0, fill(low, keyrange::LOW_ID, "First key that plays this module"));
		pitchMenu::addPitches(high, 0, fill(high, keyrange::HIGH_ID, "Last key that plays this module"));
		octave.addItemList(fill(octave, keyrange::OCTAVE_ID, "Octave the keys sound on a module that follows the notes"), 1);
		using Link = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
		lowLink = std::make_unique<Link>(state, prefix + keyrange::LOW_ID, low);
		highLink = std::make_unique<Link>(state, prefix + keyrange::HIGH_ID, high);
		octaveLink = std::make_unique<Link>(state, prefix + keyrange::OCTAVE_ID, octave);
	}

	void resized() override
	{
		const int gap = ui::Spacing{}.md, width = (getWidth() - 2 * gap) / 3;
		auto area = getLocalBounds();
		low.setBounds(area.removeFromLeft(width));
		area.removeFromLeft(gap);
		high.setBounds(area.removeFromLeft(width));
		area.removeFromLeft(gap);
		octave.setBounds(area);
	}

private:
	juce::ComboBox low, high, octave;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> lowLink, highLink, octaveLink;
};

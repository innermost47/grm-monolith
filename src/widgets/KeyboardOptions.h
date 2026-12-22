// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "PitchMenu.hpp"
#include "../core/KeyRangeConstants.hpp"
#include "../core/TouchConstants.hpp"
#include "../core/WheelConstants.hpp"
#include "../models/ui.hpp"

// The keys that play a module, when they do, the octave they sound and the reach of the pitch wheel, on one row.
class KeyboardOptions final : public juce::Component
{
public:
	KeyboardOptions(juce::AudioProcessorValueTreeState &state, const juce::String &prefix)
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
		bend.addItemList(fill(bend, wheels::RANGE_ID, "How far the pitch wheel bends held notes. A sitar and a guzheng bend by their own reach."), 1);
		trigger.addItemList(fill(trigger, touch::TRIGGER_ID, "Play the module as the key goes down, or as it comes back up"), 1);
		using Link = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
		lowLink = std::make_unique<Link>(state, prefix + keyrange::LOW_ID, low);
		highLink = std::make_unique<Link>(state, prefix + keyrange::HIGH_ID, high);
		octaveLink = std::make_unique<Link>(state, prefix + keyrange::OCTAVE_ID, octave);
		triggerLink = std::make_unique<Link>(state, prefix + touch::TRIGGER_ID, trigger);
		bendLink = std::make_unique<Link>(state, prefix + wheels::RANGE_ID, bend);
	}

	void resized() override
	{
		const int gap = ui::Spacing{}.md, width = (getWidth() - 4 * gap) / 5;
		auto area = getLocalBounds();
		for (auto *menu : {&low, &high, &trigger, &octave, &bend})
		{
			menu->setBounds(area.removeFromLeft(width));
			area.removeFromLeft(gap);
		}
	}

private:
	juce::ComboBox low, high, trigger, octave, bend;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> lowLink, highLink, triggerLink, octaveLink, bendLink;
};

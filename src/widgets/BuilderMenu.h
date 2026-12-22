// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "KnobWriter.h"

// A menu of ready-made instruments for one module: choosing one also turns the knobs that build it.
class BuilderMenu : public juce::ComboBox
{
public:
	BuilderMenu(juce::AudioProcessorValueTreeState &state, const juce::String &prefix, const char *suffix, bool buildsFirst = false)
		: knobs(state, prefix), id(suffix),
		  link(*state.getParameter(prefix + suffix), [this](float value)
			{ chosen = juce::roundToInt(value); setSelectedId(chosen + 1, juce::dontSendNotification); })
	{
		const auto &parameter = *state.getParameter(prefix + suffix);
		setName(parameter.getName(128));
		addItemList(parameter.getAllValueStrings(), 1);
		onChange = [this, buildsFirst]
		{
			const int next = getSelectedId() - 1;
			if (next < 0 || next == chosen)
				return;
			knobs.set(id, next);
			if (next > 0 || buildsFirst)
				build(next);
		};
		link.sendInitialUpdate();
	}

protected:
	// Called for the first choice, the plain body, only if the menu asked for it.
	virtual void build(int choice) = 0;
	const KnobWriter knobs;

private:
	const juce::String id;
	int chosen = 0;
	juce::ParameterAttachment link;
};

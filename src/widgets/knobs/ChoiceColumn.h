// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/knobs/IconWell.h"
#include "widgets/knobs/ParamControl.h"

// The few values of a parameter side by side, an icon for each, the chosen one lit.
class ChoiceColumn : public ParamControl
{
public:
	ChoiceColumn(UiContext &context, const juce::String &parameterId, juce::Colour accent);

	void resized() override { well.setBounds(getLocalBounds()); }

	const IconWell &icons() const { return well; }
	int getChoice() const { return well.getChoice(); }
	IconButton *button(int value) const { return well.button(value); }

protected:
	void offer(std::vector<ui::ChoiceButton> offered); // none: it has nothing to say here
	// The value that is heard, where the one that is kept means nothing.
	virtual int heard(int value) const { return value; }

private:
	juce::Rectangle<int> captionBounds() const override { return {}; }
	void show() { well.light(heard(kept)); }

	IconWell well;
	juce::ParameterAttachment link;
	int kept = 0;
};

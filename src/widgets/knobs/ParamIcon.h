// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/shell/IconButton.h"
#include "widgets/knobs/ParamControl.h"

// An on/off parameter as a small icon that stays lit.
class ParamIcon final : public ParamControl
{
public:
	ParamIcon(UiContext &context, const juce::String &parameterId, juce::Colour accent, ui::IconId icon, const juce::String &tip);
	void resized() override { button.setBounds(getLocalBounds()); }
	IconButton &getButton() { return button; }

private:
	juce::Rectangle<int> captionBounds() const override { return {}; }
	IconButton button;
	juce::AudioProcessorValueTreeState::ButtonAttachment link;
};

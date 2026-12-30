// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/knobs/ParamControl.h"

// An on/off parameter as a small key that stays lit: a mute, a solo.
class ParamButton final : public ParamControl
{
public:
	ParamButton(UiContext &context, const juce::String &parameterId, juce::Colour accent, const juce::String &off, const juce::String &on = {});
	void resized() override { button.setBounds(getLocalBounds()); }
	juce::TextButton &getButton() { return button; }

private:
	juce::Rectangle<int> captionBounds() const override { return {}; }
	juce::TextButton button;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> link;
};

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <array>
#include "core/SitarKeys.hpp"
#include <memory>
#include <vector>
#include "core/TarabTuning.h"
#include "models/ui.hpp"

class TarabEditor final : public juce::Component
{
public:
	TarabEditor(juce::AudioProcessorValueTreeState &state, const juce::String &prefix);
	void setTrigger(int gesture, int key)
	{
		triggers[gesture] = key;
		repaint();
	}
	void resized() override;
	void paint(juce::Graphics &g) override;

private:
	using Rectangle = juce::Rectangle<int>;
	void attach(juce::ComboBox &menu, const juce::String &id, int firstPitch = -1);
	void refresh();
	void followRaga();
	int pitch(int slot) const;
	Rectangle row(int index) const;
	void drawRow(juce::Graphics &g, int index) const;

	std::array<int, instrument::sitar::COUNT> triggers{};
	const ui::Dimensions sizes;
	const ui::Spacing spacing;
	const ui::Typography type;
	juce::AudioProcessorValueTreeState &parameters;
	juce::ToggleButton enable{"Enable tarab"}, solo{"Solo tarab"}, play{"Play tarab"};
	juce::ToggleButton sweep{"Sweep"}, automatic{"Auto"};
	juce::Slider level, gap;
	juce::TextButton follow{"Reset all to raga"};
	juce::ComboBox raga, tonic;
	std::array<juce::ComboBox, instrument::tarab::CAPACITY> wires;
	std::vector<std::unique_ptr<juce::ParameterAttachment>> links;
	juce::AudioProcessorValueTreeState::ButtonAttachment enableLink, soloLink, playLink, sweepLink, autoLink;
	juce::AudioProcessorValueTreeState::SliderAttachment levelLink, gapLink;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TarabEditor)
};

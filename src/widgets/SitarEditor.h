// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/TarabEditor.h"
#include <array>
#include <memory>

class SitarEditor final : public juce::Component
{
public:
	SitarEditor(juce::AudioProcessorValueTreeState &, const juce::String &prefix, bool rhythm);
	void resized() override;
	void paint(juce::Graphics &) override;

private:
	enum Page { tuning, rhythm, play, pages };
	void select(Page);
	void assign(int gesture, int key);
	void diagram(juce::Graphics &, juce::Rectangle<int>);
	juce::Rectangle<int> keyRow(int gesture) const;

	const ui::Dimensions sizes;
	const ui::Spacing space;
	const ui::Typography type;
	Page page = tuning;
	std::array<juce::TextButton, pages> tabs;
	TarabEditor tarabPanel;
	juce::ToggleButton enable{"Enable Chikari on this module"}, pa{"Include lower Pa when the raga contains it"};
	juce::TextButton reset{"Reset MIDI keys"};
	static constexpr int count = instrument::sitar::COUNT;
	std::array<juce::ComboBox, count> menus;
	std::array<int, count> keys{};
	std::array<std::unique_ptr<juce::ParameterAttachment>, count> links;
	juce::AudioProcessorValueTreeState::ButtonAttachment enableLink, paLink;
	juce::ParameterAttachment layoutLink;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SitarEditor)
};

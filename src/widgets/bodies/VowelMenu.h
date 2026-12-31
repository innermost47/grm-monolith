// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/winds/Vowels.h"
#include "widgets/shell/MenuPill.h"
#include "widgets/shell/UiContext.h"

// The vowel a mouth makes. It reads the organs and writes them, and keeps nothing of its own: turn one, and the name goes.
class VowelMenu final : public juce::Component, private juce::AsyncUpdater, private juce::AudioProcessorValueTreeState::Listener
{
public:
	VowelMenu(UiContext &context, int module);
	~VowelMenu() override;

	MenuPill &getPill() { return pill; }
	int getChoice() const; // of Vowels, or Vowels::NONE
	void choose(int vowel); // in a single step to undo

	void resized() override { pill.setBounds(getLocalBounds()); }

private:
	void parameterChanged(const juce::String &, float) override { triggerAsyncUpdate(); }
	void handleAsyncUpdate() override { refresh(); }
	void refresh();
	void open();

	UiContext &ui;
	const juce::String prefix;
	MenuPill pill;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VowelMenu)
};

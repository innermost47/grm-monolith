// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>
#include "widgets/keys/Wheel.h"

// A number the hand pulls up or down, one by one. Under the mouse an arrow shows above it and another below: a click on them
// goes by one. A double click types it.
class NumberDrag final : public juce::Component, public juce::SettableTooltipClient
{
public:
	explicit NumberDrag(const juce::String &name);

	void show(const juce::String &text); // unless it is being typed
	// How far from where the hand went down, up to the last call, where `done` is true.
	std::function<void(int by, bool done)> onPull;
	std::function<void(const juce::String &)> onType;

	void paint(juce::Graphics &g) override;
	void resized() override { text.setBounds(getLocalBounds().reduced(0, ARROW)); }
	void mouseEnter(const juce::MouseEvent &) override { repaint(); }
	void mouseExit(const juce::MouseEvent &) override { repaint(); }
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;
	void mouseDoubleClick(const juce::MouseEvent &e) override;
	void mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &wheel) override;

private:
	static constexpr int ARROW = 7; // px, above and below the number
	void pull(int by, bool done);
	juce::Label text;
	Wheel turns;
	int pulled = 0;
	bool pulling = false;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NumberDrag)
};

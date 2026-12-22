// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <vector>
#include "UiContext.h"

// The keyboard under a view: the keys to play, lit in the colour of the module that sounds them, and over them the part of the
// keyboard each module answers to, whose ends are pulled.
class KeyboardDock final : public juce::Component, public juce::SettableTooltipClient, private FrameClock::Listener
{
public:
	explicit KeyboardDock(UiContext &context);
	~KeyboardDock() override;

	static int preferredHeight();
	juce::Rectangle<float> keyBounds(int note) const;
	juce::Rectangle<float> rangeBounds(int module) const;

	void paint(juce::Graphics &g) override;
	void mouseMove(const juce::MouseEvent &e) override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;

private:
	struct End
	{
		int module = -1;
		bool high = false;
	};
	void frame(double elapsedSeconds) override;
	int keyAt(juce::Point<float> position) const;
	End endAt(juce::Point<float> position) const;
	juce::RangedAudioParameter &range(int module, bool high) const;
	int limit(int module, bool high) const;
	void press(int note, float velocity);

	UiContext &ui;
	std::array<int, 128> lit;		 // the module that sounds each key, -1 for none
	std::vector<int> limits;		 // as drawn
	int pressed = -1;
	End pulled;
};

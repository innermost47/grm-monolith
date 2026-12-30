// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include "widgets/knobs/ParamWatch.h"
#include "widgets/keys/PianoLayout.h"
#include "widgets/shell/UiContext.h"

// The part of the keyboard that plays each module, a stroke over its keys: pulled by an end, or moved as a whole. Its name and
// its keys are written over it when there is room.
class KeyRanges final : public juce::Component, public juce::SettableTooltipClient, private FrameClock::Listener
{
public:
	explicit KeyRanges(UiContext &context);
	~KeyRanges() override;

	void lineUp(const PianoLayout &keys);
	juce::Rectangle<float> bar(int module) const;

	void paint(juce::Graphics &g) override;
	void mouseMove(const juce::MouseEvent &e) override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;
	void mouseDoubleClick(const juce::MouseEvent &e) override; // the whole keyboard again

private:
	enum class Part { None, Low, High, Whole };
	struct Hold
	{
		int module = -1;
		Part part = Part::None;
	};
	void frame(double elapsedSeconds) override;
	Hold holdAt(juce::Point<float> position) const;
	juce::RangedAudioParameter &limit(int module, bool high) const;
	int key(int module, bool high) const;
	juce::String span(int module) const; // in words
	void place(int module, int low, int high);
	void release();

	UiContext &ui;
	PianoLayout piano;
	KeyScale scale;
	ParamWatch moved;
	Hold held;
	int grabbed = 0, lowBefore = 0, highBefore = 0;
	int shownModule = -1, names = -1; // the module, and the version of what they are called
};

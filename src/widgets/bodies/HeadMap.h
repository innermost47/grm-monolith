// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include "core/drums/DrumKit.h"
#include "widgets/shell/UiContext.h"

// The head of a drum from above: where each pad lands, from the centre to the rim. A mark is pulled in or out. The way round
// says nothing: the sixteen are only spread out to be told apart.
class HeadMap final : public juce::Component, public juce::SettableTooltipClient, private FrameClock::Listener
{
public:
	HeadMap(UiContext &context, int module);
	~HeadMap() override;

	void choose(int pad);
	std::function<void(int pad)> onChoose;
	juce::Point<float> markOf(int pad) const { return at(pad, kit.landing(pad)); }

	void paint(juce::Graphics &g) override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;

private:
	void frame(double elapsedSeconds) override;
	juce::Point<float> at(int pad, double landing) const;
	juce::Rectangle<float> head() const;
	int markAt(juce::Point<float> position) const;

	UiContext &ui;
	const int module;
	const instrument::DrumKit kit;
	int chosen = 0;
	juce::RangedAudioParameter *held = nullptr;
	float grab = 0.0f, before = 0.0f; // where the hand took it, and where the pad was
	unsigned long long drawn = 0;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HeadMap)
};

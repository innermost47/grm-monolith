// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "../models/BodyHandle.hpp"
#include "../models/BodyPose.hpp"
#include "UiContext.h"

// The body of a module, alive: it moves as it sounds, and pulling its lines turns the knobs. The note it plays and the breath
// of who blows are written under it.
class BodyView final : public juce::Component, public juce::SettableTooltipClient, private FrameClock::Listener
{
public:
	BodyView(UiContext &context, int module);
	~BodyView() override;

	void paint(juce::Graphics &g) override;
	void mouseMove(const juce::MouseEvent &e) override;
	void mouseExit(const juce::MouseEvent &e) override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;

	// Where a knob's handle is, in this component; nothing when the body has none for it.
	std::optional<juce::Point<float>> handleOf(const juce::String &suffix) const;

private:
	void frame(double elapsedSeconds) override;
	ui::BodyPose pose() const;
	float share(const char *suffix) const; // of the knob's travel, the gesture that moves it with it
	int handleAt(juce::Point<float> position) const;
	juce::Rectangle<float> drawing() const;
	juce::String noteText() const;
	juce::RangedAudioParameter *parameterOf(const std::string &suffix) const;

	UiContext &ui;
	const int module;
	const juce::String prefix;
	std::vector<ui::BodyHandle> handles;
	std::vector<float> shown; // the pose last drawn
	float energy = 0.0f, air = -1.0f;
	bool inhaling = false;
	double time = 0.0, waited = 0.0;
	juce::String note;
	int hovered = -1, pulled = -1;
	float acrossFrom = 0.0f, alongFrom = 0.0f;
};

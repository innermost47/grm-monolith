// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "../models/BodyHandle.hpp"
#include "BodyMotion.h"

// The body of a module on its living ground, alive: it moves as it sounds, and pulling its lines turns the knobs. The note it plays and
// the breath of who blows are written under it.
class BodyView final : public juce::Component, public juce::SettableTooltipClient, private FrameClock::Listener
{
public:
	BodyView(UiContext &context, int module);
	~BodyView() override;

	// px at its top, which others are drawn over; its corners, round at the foot too or not.
	void setGround(int headHeight, float cornerRadius, bool footToo);
	void keepFoot(int px) { taken = px; } // of its foot, at the right: others are drawn there
	juce::Rectangle<int> airBounds() const; // what it says of the breath

	void paint(juce::Graphics &g) override;
	void mouseMove(const juce::MouseEvent &e) override;
	void mouseExit(const juce::MouseEvent &e) override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;

	// Where a knob's handle is, in this component; nothing when the body has none for it.
	std::optional<juce::Point<float>> handleOf(const juce::String &suffix) const;
	const ui::BodyPose &pose() const { return motion.pose(); } // as it is seen now

private:
	void frame(double elapsedSeconds) override;
	int handleAt(juce::Point<float> position) const;
	juce::Rectangle<float> drawing() const;
	juce::Rectangle<int> foot() const;
	juce::String airText() const;
	juce::String noteText() const;
	void paintAir(juce::Graphics &g) const;
	juce::RangedAudioParameter *parameterOf(const std::string &suffix) const;

	UiContext &ui;
	const int module;
	const juce::String prefix;
	std::vector<ui::BodyHandle> handles;
	juce::AffineTransform placed; // from the sheet they are drawn on
	BodyMotion motion;
	int head = 0;
	float corner = 0.0f;
	bool roundFoot = false;
	int taken = 0;
	juce::String note;
	int hovered = -1, pulled = -1;
	float acrossFrom = 0.0f, alongFrom = 0.0f;
};

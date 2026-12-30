// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/bodies/BodyHandle.hpp"
#include "widgets/bodies/BodyMotion.h"
#include "widgets/bodies/DrawingHand.h"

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
	void keepLeft(int px) { side = px; } // of its left: the body is drawn beside
	void setPlayed(bool byHand); // a click sounds it where it is touched, instead of pulling its lines
	juce::Rectangle<int> airBounds() const; // what it says of the breath

	void paint(juce::Graphics &g) override;
	void mouseMove(const juce::MouseEvent &e) override;
	void mouseExit(const juce::MouseEvent &e) override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;

	// Where a knob's handle is, in this component; nothing when the body has none for it.
	std::optional<juce::Point<float>> handleOf(const juce::String &suffix) const;
	std::vector<ui::TouchLine> getLines() const; // where it is played, in this component
	const ui::BodyPose &pose() const { return motion.pose(); } // as it is seen now

private:
	void frame(double elapsedSeconds) override;
	int handleAt(juce::Point<float> position) const;
	juce::Rectangle<float> drawing() const;
	juce::Rectangle<int> foot() const;
	juce::String airText() const;
	juce::String noteText() const;
	void paintAir(juce::Graphics &g) const;
	bool struck() const; // at one point, which is heard
	void point(std::optional<juce::Point<float>> place); // where the hand is
	std::optional<juce::Point<float>> mark() const; // what it would play, there
	juce::RangedAudioParameter *parameterOf(const std::string &suffix) const;

	UiContext &ui;
	const int module;
	const juce::String prefix;
	std::vector<ui::BodyHandle> handles;
	std::vector<ui::TouchLine> lines;
	std::unique_ptr<DrawingHand> hand; // when the drawing is played
	std::optional<juce::Point<float>> pointed;
	juce::AffineTransform placed; // from the sheet they are drawn on
	BodyMotion motion;
	int head = 0;
	float corner = 0.0f;
	bool roundFoot = false;
	int taken = 0, side = 0;
	juce::String note;
	int hovered = -1, pulled = -1;
	float acrossFrom = 0.0f, alongFrom = 0.0f;
};

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "light/TableRipple.h"
#include "models/bodies/BodyPose.hpp"
#include "widgets/bodies/BodyFigure.h"
#include "widgets/bodies/StringsMotion.h"

// How the body of a module looks now, for whoever draws it: its measures as the knobs and the gestures make them, how much it
// moves, its light, the air of who blows.
class BodyMotion
{
public:
	enum class Asleep { Hidden, Shown }; // the body of a module that is switched off
	BodyMotion(UiContext &context, int module, Asleep asleep = Asleep::Hidden);

	bool advance(double elapsedSeconds); // true when it must be drawn again
	const ui::BodyPose &pose() const { return now; }
	const instrument::light::LightBoard::Module &light() const;
	void paintGround(juce::Graphics &g, const juce::Path &ground) const; // what it is drawn on, lit by what it sounds
	void paintDisc(juce::Graphics &g, juce::Point<float> centre, float radius) const; // the same without a frame, fading into what is behind: full lungs, full radius
	float air() const { return breath; } // 0 to 1; negative when nobody blows
	bool inhaling() const { return drawing; }
	bool blowing() const { return sounding; }

private:
	void read();
	void readTable(); // the body under the bridge, for a string that has one
	float share(const char *suffix) const; // of the knob's travel, the gesture that moves it with it

	UiContext &ui;
	const int module;
	const bool always; // drawn, switched on or not
	const juce::String prefix;
	ui::BodyPose now;
	BodyFigure figure;
	StringsMotion strings;
	instrument::light::TableRipple ripple;
	std::vector<float> shown; // the measures last drawn
	float breath = -1.0f;
	bool sounding = false;
	bool drawing = false, lit = false, relaid = false;
	unsigned solved = 0;
	double waited = 0.0;
};

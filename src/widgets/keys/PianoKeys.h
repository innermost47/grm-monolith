// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "widgets/keys/DroneMarks.h"
#include "widgets/keys/HeldKey.h"
#include "widgets/keys/KeyMarks.h"
#include "widgets/keys/MouthMarks.h"
#include "widgets/knobs/ParamWatch.h"
#include "widgets/keys/PianoLayout.h"
#include "widgets/keys/tuning/TuningShifts.h"
#include "widgets/shell/UiContext.h"

// The keys to play with the mouse, lit in the colour of the module that sounds them; those that no module answers are darker.
// One that starts a drone has a tab of that colour, and is all of it while the drone sounds.
class PianoKeys final : public juce::Component, public juce::TooltipClient, private FrameClock::Listener
{
public:
	explicit PianoKeys(UiContext &context);
	~PianoKeys() override;

	const PianoLayout &getLayout() const { return layout; }
	juce::Rectangle<float> keyBounds(int note) const { return layout.key(note, static_cast<float>(getHeight())); }

	KeyMarks marksOf(int note) const; // what is written on it

	juce::String getTooltip() override; // of a key its scale has moved, or that is one of a mouth
	void paint(juce::Graphics &g) override;
	void resized() override { layout = PianoLayout(static_cast<float>(getWidth())); }
	void mouseDown(const juce::MouseEvent &e) override { mouseDrag(e); }
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &) override { press(-1, 0.0f); }

private:
	void frame(double elapsedSeconds) override;
	int keyAt(juce::Point<float> position) const;
	void press(int note, float velocity);
	void listen(); // which keys play something, and whose scale they are in
	float shiftOf(int note) const; // cents
	bool lettersMoved(); // those of the computer, or who has them
	juce::juce_wchar letterOf(int note) const; // 0 for none
	void paintLetter(juce::Graphics &g, int note, juce::Rectangle<float> place) const;

	UiContext &ui;
	PianoLayout layout;
	ParamWatch heard;
	DroneMarks drones; // the keys that start one wear the colour of its module
	MouthMarks mouths; // and those that are one, what they are
	std::array<int, 128> lit;	   // the module that sounds each key, -1 for none
	std::array<bool, 128> answered{}; // by a module at least
	std::array<int, 128> tuner{}; // the module in hand if it answers, or the first that does; -1 for none
	int chosen = -1;
	std::array<TuningShifts::Cents, instrument::NUM_MODULES> shifts{}; // as they were painted
	HeldKey hand;
	int letters = -1; // as they were painted
	bool lettersFree = true;
};

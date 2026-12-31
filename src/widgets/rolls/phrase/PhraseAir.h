// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <optional>
#include "models/bodies/BodyModuleParams.hpp"
#include "models/winds/AirLine.hpp"
#include "widgets/rolls/phrase/PhraseBoard.h"

// Over the notes: the air that whoever blows will have, all along, and the commas where they breathe in. A click writes one, it is
// moved by its middle and made longer by its edges. A red one is a breath nobody wrote: the lungs were empty.
class PhraseAir final : public PhraseBoard
{
public:
	explicit PhraseAir(PhraseSheet &sheet);

	void setFlat(bool on); // a line to look at
	// What blows the track, as last solved: the line is counted again when something of it has changed. `blows`: whether somebody does.
	void foresee(const instrument::BodyModuleParams &sound, bool changed, bool blows);
	int findBreaths(); // writes those that are missing, and says how many
	const instrument::AirLine &line() const { return air; }
	bool isForeseen() const { return known; } // where the air ends can be told

	void act(instrument::ClipAct act) override;
	bool displaysLock() const override { return sheet.isLocked(instrument::AIR_LANE); }
	bool keyPressed(const juce::KeyPress &key) override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;
	void mouseMove(const juce::MouseEvent &e) override;

private:
	enum class Drag { None, Pan, Stretch, Move, Start, End };
	struct Hold
	{
		instrument::BreathMark mark;
		Drag by;
	};
	void paintBoard(juce::Graphics &g) override;
	void paintLine(juce::Graphics &g, bool secondTime) const;
	void paintComma(juce::Graphics &g, const instrument::BreathMark &mark, juce::Colour colour, bool written) const;
	juce::String describe(juce::Point<float> position) const override;
	juce::String silence() const; // why there is no line
	std::optional<Hold> holdAt(juce::Point<float> position) const;
	const instrument::BreathMark *gaspAt(juce::Point<float> position) const;
	double usual() const; // quarters, of a breath that is written in a click
	void write(instrument::BreathMark mark); // where the one in the hand was
	void remove(instrument::BreathMark mark);
	void showMenu(juce::Point<float> position);

	instrument::AirLine air;
	instrument::BodyModuleParams blown;
	instrument::PhraseBank::Shared counted; // the phrase of that line
	double tempo = 0.0;						// s a quarter, of it
	bool known = false, somebody = false, flat = false;
	Drag drag = Drag::None;
	instrument::Phrase before; // when the button went down
	std::optional<instrument::BreathMark> selected;
	instrument::BreathMark grabbed;
	double grabTime = 0.0;
	bool editing = false;
};

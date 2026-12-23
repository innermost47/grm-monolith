// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <optional>
#include "PhraseBoard.h"

// The notes of a phrase, as on a piano roll, under a ruler and the strip of the loop. A click takes a note, a frame takes
// several, a double click adds or removes one; what is taken moves with the mouse and with the arrows.
class PhraseRoll final : public PhraseBoard
{
public:
	explicit PhraseRoll(PhraseSheet &sheet);

	void fitPitch(bool always); // shows every note; unless `always`, only when one is out of sight
	void shiftPitch(int semitones);
	void zoomPitch(int semitones); // more, or fewer
	const instrument::Phrase::Notes &chosen() const { return taken; }
	juce::Rectangle<float> boundsOf(const instrument::PhraseNote &note) const { return frame.bounds(note); }
	std::optional<int> pointedNote() const { return pointed; }

	std::function<void()> onPitchChange; // its rows, or the one under the pointer

	void follow() override;
	void resized() override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;
	void mouseMove(const juce::MouseEvent &e) override;
	void mouseExit(const juce::MouseEvent &e) override;
	bool keyPressed(const juce::KeyPress &key) override;

private:
	enum class Drag { None, Pan, Stretch, Frame, Move, Start, End, Velocity, LoopStart, LoopEnd, LoopMove };
	juce::Rectangle<float> plotArea() const override;
	void paintUnder(juce::Graphics &g) override;
	void paintBoard(juce::Graphics &g) override;
	void paintRuler(juce::Graphics &g) const;
	juce::String describe(juce::Point<float> position) const override;

	std::optional<std::size_t> noteAt(const instrument::Phrase &p, juce::Point<float> position) const;
	bool isTaken(const instrument::PhraseNote &note) const;
	void take(instrument::Phrase::Notes notes);
	Drag dragAt(const instrument::Phrase &p, const juce::MouseEvent &e) const;
	void beginEdit(Drag gesture);
	bool addNote(juce::Point<float> position, const juce::ModifierKeys &mods); // and takes it
	// Applies `change` to what is taken, in a phrase that holds the rest as it was.
	void change(const instrument::Phrase &from, const instrument::Phrase::Notes &notes, const std::function<void(instrument::PhraseNote &, double length)> &how);
	void nudge(double quarters, int semitones);
	void removeTaken();
	void run(int item, juce::Point<float> position);
	void showMenu(juce::Point<float> position);
	void setPointed(std::optional<int> note);
	void showRows(int count); // around the note in the middle
	void keepRows();		  // what is seen now is what was asked for

	float rowAsked = 0.0f;	   // px for a semitone: a taller roll shows more of them
	double middleAsked = 60.0; // note
	juce::Rectangle<float> loopStrip, ruler;
	instrument::Phrase::Notes taken, origin; // what is chosen, now and when the button went down
	instrument::Phrase before;				 // the phrase when the button went down
	instrument::PhraseNote grabbed;
	Drag drag = Drag::None;
	double grabTime = 0.0;
	bool moved = false, editing = false;
	juce::Rectangle<float> lasso;
	std::optional<int> pointed;
};

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>
#include "core/sequencer/EditHistory.h"
#include "models/rolls/NoteVoice.hpp"
#include "models/sequencer/SequenceClipboard.hpp"
#include "models/rolls/PhraseView.hpp"
#include "models/sequencer/SequencerData.h"

// The phrase on the desk and how it is looked at, shared by the boards that show it: the notes, and a curve for each knob.
// Every change is written in the project at once; a gesture is one step of the undo history.
class PhraseSheet
{
public:
	PhraseSheet(instrument::SequencerData &data, instrument::EditHistory &history, instrument::SequenceClipboard &copied) : sequencer(data), edits(history), clipboard(copied) {}

	void open(instrument::PatternId pattern, const instrument::PhraseView &view, juce::Colour ink);
	instrument::PatternId getPattern() const { return pattern; }
	int getTrack() const { return pattern.track; }
	juce::Colour ink() const { return colour; }
	instrument::SequencerData &data() const { return sequencer; }
	instrument::SequencerGrid grid() const { return sequencer.trackGrid(pattern); }

	instrument::Phrase phrase() const { return sequencer.phrases.edit(pattern); }
	const instrument::Phrase &drawn() const; // the last one seen
	bool refresh();							 // whether somebody else changed it
	double playhead() const;				 // quarter notes, negative when it does not play

	// A gesture: begin, publish as often as it moves, end. Touching a note makes the track play its phrase; touching a
	// curve leaves it on its steps, with the curve over them.
	enum class Touched { Notes, Curves };
	void begin();
	void publish(instrument::Phrase phrase, Touched touched);
	void end();
	void edit(Touched touched, const std::function<void(instrument::Phrase &)> &change);
	void quantize(const instrument::Quantize &grid);

	// What its notes depend on besides, for whoever draws them.
	const instrument::NoteVoice &getVoice() const { return voice; }
	void setVoice(const instrument::NoteVoice &now);

	const instrument::PhraseView &view() const { return shown; }
	void setView(double start, double end);
	void followPlayhead(); // the page that holds it, when it has left the one shown
	void keepRows(double low, double high, float height) { shown.low = low; shown.high = high; shown.rowHeight = height; }
	void fit() { setView(0.0, phrase().length); }
	void select(double from, double to); // the same moment twice: nothing
	void setLane(int lane);
	using Stretch = std::pair<double, double>;
	Stretch stretch() const; // what a shape applies to: the selection, or the whole phrase
	Stretch piece() const;	 // what is copied: the selection, or the bars in sight when it is not there
	bool seesSelection() const { return shown.hasSelection() && shown.selectionStart < shown.end && shown.selectionEnd > shown.start; }
	double snapped(double time, const juce::ModifierKeys &mods) const;

	bool isLocked(int lane) const { return drawn().locked[static_cast<std::size_t>(lane)]; }
	void lock(int lane, bool on);

	void copy(instrument::PhraseLanes lanes, Stretch part);
	void keep(instrument::PhraseClip clip) { clipboard.take(std::move(clip)); } // copied by other means
	bool canPaste() const { return clipboard.holdsPhrase(); }
	void paste(int lane, double at);
	void erase(instrument::PhraseLanes lanes, Stretch part);
	void duplicate(instrument::PhraseLanes lanes, Stretch part);

	double snap = instrument::SEQ_STEP_IN_QUARTERS; // quarter notes, 0: free
	bool framing = false; // a drag over the notes takes them in a frame, instead of writing one
	bool ghosts = true, recording = false;
	int hand = instrument::NOTE_LANE; // the lane that was clicked last
	std::function<void()> onChange;	  // the view or the phrase
	// Before anything goes; without it, nothing is asked. A detail is a note or a point, not all of them.
	using Asking = std::function<void(bool detail, const juce::String &title, const juce::String &message, std::function<void()> then)>;
	Asking confirm = [](bool, const juce::String &, const juce::String &, std::function<void()> then) { then(); };
	void confirmErase(instrument::PhraseLanes lanes); // of the selected stretch, or of the whole

private:
	void changed();
	static Touched touchedBy(instrument::PhraseLanes lanes) { return lanes[instrument::NOTE_LANE] ? Touched::Notes : Touched::Curves; }

	instrument::SequencerData &sequencer;
	instrument::EditHistory &edits;
	instrument::SequenceClipboard &clipboard; // of every track
	instrument::PatternId pattern{0, 0, 0};
	juce::Colour colour;
	instrument::PhraseView shown;
	instrument::NoteVoice voice;
	instrument::PhraseBank::Shared seen, gestureStart;
	int gestures = 0;
};

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "widgets/gestures/CurveRack.h"
#include "widgets/shell/IconButton.h"
#include "widgets/modules/InstrumentName.h"
#include "widgets/rolls/phrase/PhraseAir.h"
#include "widgets/rolls/phrase/PhraseAirHead.h"
#include "widgets/rolls/phrase/PhraseKeys.h"
#include "widgets/rolls/phrase/PhraseRoll.h"
#include "widgets/rolls/phrase/PhraseSheet.h"
#include "widgets/rolls/RollChoice.h"
#include "widgets/rolls/RollPicker.h"
#include "widgets/rolls/StringsRoll.h"
#include "widgets/rolls/voice/SingerPanel.h"
#include "widgets/rolls/voice/SyllableLine.h"
#include "widgets/shell/MenuPill.h"
#include "widgets/rolls/NoteTools.h"
#include "widgets/knobs/NumberDrag.h"
#include "widgets/sequencer/QuantizePill.h"
#include "widgets/sequencer/tracks/TrackKnobs.h"
#include "widgets/sequencer/PatternKeys.h"
#include "widgets/shell/UiContext.h"

// A track of the sequencer over its full width, as it is played (RollKind): its notes on a piano roll or the line of its drone and, under them, a curve for each knob it moves.
// Whatever is drawn is in the project at once. The curves play over the steps as well as over the phrase.
class PhraseEditor final : public juce::Component, private juce::ScrollBar::Listener, private FrameClock::Listener
{
public:
	PhraseEditor(UiContext &context, TrackKnobs::ControlOf controls, instrument::SequenceClipboard &clipboard);
	~PhraseEditor() override;

	// With this curve in view. A track that plays its steps chooses its roll first, and nothing is written before it has.
	void open(int track, int curve = instrument::NOTE_LANE);
	void close();
	bool isOpen() const { return isVisible(); }
	bool isAsking() const { return isVisible() && asking; } // which roll
	int openedTrack() const { return track; }
	void showCurve(int target); // brings it under the eyes
	void act(instrument::ClipAct act); // on the notes, or on the curve that was clicked last
	void setFraming(bool on) { sheet.framing = on; }

	CurveRack &getCurves() { return rack; }
	PhraseAir &getAir() { return air; }

	std::function<void()> onClose, onResize; // onResize: it asks for the room of the view, or gives it back

	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	void frame(double elapsedSeconds) override;
	void scrollBarMoved(juce::ScrollBar *, double start) override;
	void begin(int curve = instrument::NOTE_LANE); // the roll is known, or it is asked
	bool load(instrument::PatternId pattern); // true if the roll has no saved framing
	void chooseRoll(bool choosing);
	void remember();
	void refresh();		 // the sheet changed
	void followSteps(); // the notes of a track that plays its steps are its steps
	void takeRoll(instrument::RollKind kind);
	void showKind();	 // what plays the track may change from anywhere
	bool airFolded() const;
	void foldAir(bool on);
	void findBreaths();
	void breathe();		 // the air over the notes, of whoever blows
	void placeBoards();	 // the notes, and the curves under them
	void sing();		 // the words, their sounds and the mouth, of whoever sings
	void stretch(const instrument::SungSound &sound, bool drawn); // a consonant twice as long, or not
	bool showsMouth() const;
	const instrument::SungWord *sungNow() const; // under the playhead
	void setLength(double quarters); // asks first when notes would go
	void pullLength(int bars, bool done);
	instrument::Phrase resized(instrument::Phrase phrase, double quarters) const;

	UiContext &ui;
	instrument::SequencerData &data;
	TrackKnobs trackKnobs;
	int track = 0;
	instrument::PatternId pattern;
	unsigned restored = 0;

	PhraseSheet sheet;
	PhraseRoll roll;
	PhraseKeys keys;
	CurveRack rack;
	NoteTools tools;
	juce::Label name, lengthLabel, readout;
	NumberDrag length{"Phrase length"};
	std::optional<instrument::Phrase> pulled; // the phrase as it was, while its length is in the hand
	InstrumentName instrument;
	PatternKeys patterns; // where there is room
	MenuPill kind{"Roll"};
	RollPicker rolls;
	StringsRoll strings;
	PhraseAir air;
	PhraseAirHead airHead;
	SyllableLine syllables;
	SingerPanel singer;
	juce::Label syllableName;
	bool words = false; // a voice roll
	unsigned solved = 0; // what the air was counted from
	bool airy = false;	 // somebody breathes here
	bool offered = false; // the breath, to a drone
	bool asking = false;
	instrument::RollKind playing = instrument::RollKind::Steps; // as it is shown
	juce::ComboBox snap;
	QuantizePill quantize;
	IconButton lock, chords, loop, ghosts, fit, whole;
	juce::TextButton close_{"Close"};
	juce::ScrollBar scroll{false};

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PhraseEditor)
};

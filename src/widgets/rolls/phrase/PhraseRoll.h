// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <optional>
#include "core/feel/answer/LiveKeeper.h"
#include "core/rolls/PhraseLine.h"
#include "models/feel/AttackTrace.hpp"
#include "models/modules/ControlView.hpp"
#include "models/rolls/PhraseEvent.hpp"
#include "models/speech/SungSound.hpp"
#include "widgets/rolls/NotePreview.h"
#include "widgets/keys/DroneMarks.h"
#include "widgets/rolls/phrase/PhraseBoard.h"
#include "widgets/rolls/FluteTools.h"
#include "widgets/rolls/RollBrushBar.h"
#include "widgets/rolls/voice/VoiceTools.h"
#include "widgets/rolls/voice/WordField.h"

// The notes of a phrase, as on a piano roll, under a ruler and the strip of the loop, or alone where room is short. A click takes a note, a frame takes
// several, a double click adds or removes one; what is taken moves with the mouse and with the arrows. Two fingers, or the
// wheel, go up and down the notes. What is written or taken is heard (NotePreview). A drone is drawn there instead, as one line, with its events above it.
class PhraseRoll final : public PhraseBoard
{
public:
	enum class Ruler { With, Without };
	PhraseRoll(UiContext &context, PhraseSheet &sheet, Ruler ruler = Ruler::With);

	void reopen() { place = {}; } // a different project may show the same pattern
	void fitPitch(); // shows every note
	void shiftPitch(double semitones);
	void zoomPitch(double factor, float y); // the row under the pointer stays there
	const instrument::Phrase::Notes &chosen() const { return taken; }
	juce::Rectangle<float> boundsOf(const instrument::PhraseNote &note) const { return frame.bounds(note); }
	// Moves the chosen notes by `by`: their velocity, or a knob (by its travel, from where it stands: `knob`) for as long as they last.
	// From where they were when the hand took them; `done` when it lets go.
	void shapeChosen(int lane, float by, float knob, bool done);
	std::optional<int> pointedNote() const { return pointed; }
	double knob() const; // semitones where Tune stands
	const juce::String &said() const { return waveWord; } // why a line painted with Animate rests
	double pitchOf(const instrument::PhraseNote &note, double time) const { return instrument::PhraseLine::pitchAt(sheet.drawn(), note, time, knob()); }
	bool sings() const { return sheet.drawn().enabled && sheet.drawn().drone; } // a drone: a drag draws its pitch
	std::function<instrument::ControlView(int target)> control; // what a knob means on this track

	// A flute roll or not, what its flute gives, and the pace of a vibrato (Hz).
	void setFlute(bool roll, const instrument::FluteFingers &fingers, double vibratoRate);

	// A voice roll or not, whether its module says words, and the tempo (PhraseRollWords.cpp).
	void setVoice(bool roll, bool says, double secondsPerQuarter);
	void setSounds(const std::vector<instrument::SungSound> &sounds) { words = sounds; } // of its words, where they are heard
	void writeWords(); // from the note that is chosen, or the first without a word
	bool isWriting() const { return writing.has_value(); }
	std::optional<std::size_t> chosenNote() const; // of the phrase, when there is one alone
	void chooseNote(std::size_t index);
	void reword(const instrument::SungWord &word, bool done); // the one that is chosen
	std::function<void()> onMouth; // the panel of the mouth is asked, or sent away

	std::function<void()> onPitchChange; // its rows, or the one under the pointer
	std::function<void()> onBreath;		 // a brush has written the breath

	void follow() override;
	void movePlayhead() override;
	void resized() override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;
	void mouseMove(const juce::MouseEvent &e) override;
	void mouseExit(const juce::MouseEvent &e) override;
	bool displaysLock() const override { return sheet.isLocked(instrument::NOTE_LANE); }
	bool keyPressed(const juce::KeyPress &key) override;
	void act(instrument::ClipAct act) override;

private:
	enum class Drag { None, Trace, Shake, Breathe, Point, Pan, MoveEvent, Sing, Shade, Stretch, Frame, Move, Start, End, Velocity, LoopStart, LoopEnd, LoopMove };
	void shade(const juce::MouseEvent &e);
	void loosen(const juce::MouseEvent &e); // Animate: the free part of a line, or one of its two pins
	// The words of a voice, and the line a hand draws of it.
	enum WordItem { Words = 2000, WordsLater, WordsEarlier, NoWords };
	instrument::StepTouch touchOf(const instrument::PhraseNote &note) const; // what it says, for a preview
	void openWord(std::size_t index);
	void placeWord();
	void stopWriting();
	void wrote(const juce::String &text, WordField::Then then);
	void wordMenu(juce::PopupMenu &menu, bool locked) const;
	void runWords(int item);
	void drawVoice(const juce::MouseEvent &e);
	void straighten(const instrument::PhraseNote &note);
	void paintWords(juce::Graphics &g) const;
	VoiceTools voiceTools;
	WordField word;
	std::vector<instrument::SungSound> words;
	std::optional<std::size_t> writing;
	double secondsPerQuarter = 0.5;
	bool speaks = true;
	// The fingers and the breath of a flute (PhraseRollFlute.cpp).
	void foldRows();
	void breathe(const juce::MouseEvent &e, bool click);
	void paintHarmonics(juce::Graphics &g) const;
	void paintStages(juce::Graphics &g) const;
	juce::String fingersOf(int key) const;
	int fingered(int key, int semitones) const; // as the hand moves it: from harmonic to harmonic on a flute without holes
	instrument::FluteFingers flute;
	FluteTools fluteTools;
	double vibratoRate = 5.0; // Hz
	int brush = 0;
	unsigned intervals = 0;
	std::vector<float> pressures;
	DroneMarks drones; // the rows of the notes they hold wear the colour of their module
	juce::Rectangle<float> plotArea() const override;
	void paintUnder(juce::Graphics &g) override;
	void paintBoard(juce::Graphics &g) override;
	void paintRuler(juce::Graphics &g) const;
	juce::String describe(juce::Point<float> position) const override;
	bool climb(double share) override;
	void paintBeyond(juce::Graphics &g) const; // where notes are out of sight
	void paintTouches(juce::Graphics &g) const;
	void paintAdded(juce::Graphics &g) const; // by Feel
	void paintWaves(juce::Graphics &g, const instrument::Phrase &p) const;
	const std::atomic<bool> &followLive;
	instrument::NoteSize &size; // of the next note that is written
	instrument::LiveKeeper &keeper;
	unsigned drawnTurn = 0;
	double liveTime = 0.0;
	std::vector<instrument::AttackMoment> marks;
	std::vector<instrument::InkPoint> ink;
	juce::Time penDown;
	bool tracing = false, waving = false; // waving: a line painted with Animate moves
	double lastWave = 0.0; // ms
	juce::String waveWord; // why it does not

	std::optional<std::size_t> noteAt(const instrument::Phrase &p, juce::Point<float> position) const;
	bool isTaken(const instrument::PhraseNote &note) const;
	void take(instrument::Phrase::Notes notes);
	Drag dragAt(const instrument::Phrase &p, const juce::MouseEvent &e) const;
	void beginEdit(Drag gesture);
	double pitchUnder(juce::Point<float> position, const juce::ModifierKeys &mods) const; // drawn near a key, it falls on it
	void sing(const juce::MouseEvent &e);
	void chooseBrush(bool detached);
	void readStroke(bool flow);
	void keepPlaying();
	void drawHand(instrument::Phrase &p, const std::vector<instrument::InkPoint> &points, bool flow) const;
	int scaleKey(double pitch) const;
	void transpose(instrument::PhraseNote &note, int semitones) const;
	void drawLine(instrument::Phrase &p, const instrument::PhraseLine::Line &line) const;
	float noteY(const instrument::PhraseNote &note, double time) const;
	int pointAt(const instrument::PhraseNote &note, juce::Point<float> position) const;
	std::optional<instrument::PhraseEvent> eventAt(juce::Point<float> position) const;
	juce::Rectangle<float> boundsOf(const instrument::PhraseEvent &event, int row) const;
	juce::Rectangle<float> eventLabel(juce::Rectangle<float> box, int target) const;
	void paintEvents(juce::Graphics &g) const;
	void droneMenu(juce::PopupMenu &menu, juce::Point<float> position) const;
	void runDrone(int item, juce::Point<float> position);
	bool addNote(juce::Point<float> position, const juce::ModifierKeys &mods); // and takes it
	// Applies `change` to what is taken, in a phrase that holds the rest as it was.
	void change(const instrument::Phrase &from, const instrument::Phrase::Notes &notes, const std::function<void(instrument::PhraseNote &, double length)> &how);
	void nudge(double quarters, int semitones);
	float shaded(float velocity, float y) const; // as the hand pulls it
	void removeTaken(), confirmTaken();
	void run(int item, juce::Point<float> position);
	void showMenu(juce::Point<float> position);
	void setPointed(std::optional<int> note);
	void showRows(double count); // around the middle
	void keepRows();			 // what is seen now is what was asked for
	void reveal();				 // a note that has just come, or moved: the rest stays where the hand left it

	const bool ruled;
	NotePreview preview;
	RollBrushBar brushes;
	int pointIndex = -1;
	float rowAsked = 0.0f;	   // px for a semitone: a taller roll shows more of them
	double middleAsked = 60.0; // semitones
	instrument::PatternId place; // the pattern it shows
	juce::Rectangle<float> loopStrip, ruler;
	instrument::Phrase::Notes known;		 // that were there last time
	instrument::Phrase::Notes taken, origin; // what is chosen, now and when the button went down
	instrument::Phrase before;				 // the phrase when the button went down
	instrument::PhraseNote grabbed;
	instrument::PhraseEvent gestureSpan;
	Drag drag = Drag::None;
	double grabTime = 0.0;
	instrument::PhraseLine::Line stroke; // under the hand, in a drone
	bool moved = false, editing = false, shaping = false, written = false; // written: by the first of two clicks
	juce::Rectangle<float> lasso;
	std::optional<int> pointed;
};

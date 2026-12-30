// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/shell/IconButton.h"
#include "widgets/gestures/CurveShapes.h"
#include "widgets/shell/DockGrip.h"
#include "widgets/shell/MenuPill.h"
#include "widgets/rolls/phrase/PhraseCurve.h"
#include "widgets/rolls/phrase/PhraseKeys.h"
#include "widgets/rolls/phrase/PhraseRoll.h"
#include "widgets/sequencer/tracks/TrackKnobs.h"

// The phrase of a track in its lane, where the steps would be: its notes, one curve, or both in the shared sequencer.
// A menu chooses the knob. A piano names the notes; the wheel, the fingers, two bars and two buttons
// move and zoom.
class LanePhrase final : public juce::Component, private juce::ScrollBar::Listener, private FrameClock::Listener
{
public:
	LanePhrase(UiContext &context, int track, TrackKnobs::ControlOf controls, instrument::SequenceClipboard &clipboard);
	~LanePhrase() override;

	std::function<void(int target)> onOpen; // the whole roll is asked for, with this curve, or NOTE_LANE
	void place(juce::Rectangle<int> grid, juce::Rectangle<int> controls);
	void selectCurve(int which);
	void write(int target);					// a curve, or the notes
	int getTarget() const { return curve.isVisible() ? curve.getTarget() : instrument::NOTE_LANE; }
	void follow();			   // the pattern its track shows, before anything is done to it
	void look(double from);		// from this moment on, as closely as now
	void setLength(double quarters);
	const PhraseSheet &getSheet() const { return sheet; }
	PhraseBoard &board();
	void act(instrument::ClipAct act, bool all); // on the bars in sight, notes and curves, or on the whole phrase
	void setFraming(bool on) { sheet.framing = on; }

	bool hitTest(int x, int y) override;
	void paint(juce::Graphics &g) override;
	void paintOverChildren(juce::Graphics &g) override;
	void resized() override;
	void visibilityChanged() override;

private:
	void frame(double elapsedSeconds) override;
	void load();
	void remember();
	void refresh();
	void chooseTarget(bool below);
	void updateShapes();
	void zoom(int way); // both ways at once
	void scrollBarMoved(juce::ScrollBar *bar, double start) override;
	bool isWhole() const;

	UiContext &ui;
	instrument::SequencerData &data;
	const int track;
	int target = instrument::NOTE_LANE;
	instrument::PatternId shown;
	unsigned restored = 0;
	TrackKnobs knobs;
	PhraseSheet sheet;
	PhraseRoll roll;
	PhraseKeys keys;
	PhraseCurve curve;
	CurveShapes shapes;
	juce::ScrollBar along{false}, up{true};
	IconButton open, closer, further, fit;
	DockGrip divider;
	juce::Rectangle<int> controls;
	int gridLeft = 0, takenHeight = 0, maximumHeight = 0;
	int selectedCurve = instrument::NOTE_LANE;
	MenuPill selector{"Curve"};
	MenuPill what{"Written here"};
	juce::String readout;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LanePhrase)
};

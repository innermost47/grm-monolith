// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/shell/IconButton.h"
#include "widgets/rolls/LanePhrase.h"
#include "widgets/sequencer/LoopDial.h"
#include "models/sequencer/ClipAct.hpp"
#include "widgets/shell/UiContext.h"

// How long a track is before it starts again, and where it stands: a dial that turns with it, and a button to take a bar off,
// or give it one more. The lane shows one page of steps, a bar as a rule, which follows the playhead or not.
class LaneLoop final : public juce::Component, private FrameClock::Listener
{
public:
	LaneLoop(UiContext &context, int track, LanePhrase &phrase);
	~LaneLoop() override;

	int first() const { return firstStep; } // of the page shown
	int end() const { return grid.pageEnd(firstStep); }
	void showStep(int step);	// the page that holds it
	std::function<void()> onChange; // another page, or another length
	std::function<void(instrument::ClipAct, bool all)> onClip; // on the page shown, or on every one
	std::function<bool()> canPaste;
	LoopDial &getDial() { return dial; }
	void setLoops(bool wanted); // off, a tanpura that plays by itself: only its ornament

	void resized() override;

private:
	void frame(double elapsedSeconds) override;
	bool playsPhrase() const { return data.phrases.enabled(data.shown(track)); }
	instrument::LoopFace phraseFace() const;
	instrument::LoopFace stepsFace(int step) const;
	void pick(double share);
	void turn(int way);
	void lengthen(int bars);
	void showMenu();
	void addClipItems(juce::PopupMenu &menu) const;
	bool runClip(int item);
	void edit(const std::function<int()> &change); // which bar to show then

	UiContext &ui;
	instrument::SequencerData &data;
	const int track;
	LanePhrase &phrase;
	LoopDial dial;
	IconButton less, more, previous, next;
	instrument::SequencerGrid grid{};
	int firstStep = 0, playing = -1;
	bool loops = true;
	instrument::PatternId shown;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LaneLoop)
};

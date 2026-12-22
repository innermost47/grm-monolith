// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <map>
#include "../core/PhraseTake.h"
#include "../models/ControlView.hpp"
#include "IconButton.h"
#include "PhraseCanvas.h"

// A track's phrase in place of the step grid: the notes and one curve at a time, chosen by name, over the full
// width of the sequencer. Closing it leaves a preview on the track; opening it again finds the same framing.
class PhraseEditor : public juce::Component, private juce::ScrollBar::Listener
{
public:
	using ControlOf = std::function<instrument::ControlView(int track, int target)>;
	PhraseEditor(instrument::SequencerData &data, instrument::EditHistory &history, instrument::PhraseRecorder &recorder, ControlOf controls);

	// Opens the track's phrase; a track that never had one starts from its steps.
	void open(int track, juce::Colour colour);
	void close();
	bool isOpen() const { return isVisible(); }
	int openedTrack() const { return track; }
	// The lane last edited, shown in front by the preview.
	int laneOf(int pattern, int whichTrack) const;

	std::function<void()> onClose;
	std::function<void(bool tall)> onResize;

	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	void scrollBarMoved(juce::ScrollBar *, double start) override;
	void follow();
	void load(int pattern);
	void remember();
	void refresh();
	void fillLanes();
	void fillShapes(juce::PopupMenu &menu);
	void chooseShape();
	void applyShape(int index);
	void startTake();
	void finishTake();
	void setLength(const juce::String &text);
	juce::String laneName(int target) const;
	juce::String describe(int target, float travel) const;

	instrument::SequencerData &data;
	instrument::EditHistory &edits;
	instrument::PhraseRecorder &tape;
	ControlOf controlOf;
	instrument::PhraseTake take;
	instrument::PhraseBank::Shared beforeTake; // what an undo of the take gives back
	bool taking = false, rolling = false;
	int track = 0, pattern = -1;
	juce::Colour colour;
	const ui::Palette &palette = ui::palette();
	std::map<std::pair<int, int>, instrument::PhraseView> views;
	std::array<instrument::ControlView, instrument::LfoRateBase> listed;
	instrument::PhraseLanes used;

	PhraseCanvas canvas;
	juce::Label name, lengthLabel, length, readout;
	juce::TextButton steps{"Steps"}, shapes{"Shapes"}, close_{"Close"};
	juce::ComboBox lane, snap;
	IconButton record{ui::IconId::record, "Record: while the sequencer plays, the knobs you move (mouse or MIDI controller) and the keys you play are written in the phrase", IconButton::Behaviour::toggle};
	IconButton pencil{ui::IconId::pencil, "Draw: hold the button and draw the curve or the notes", IconButton::Behaviour::toggle};
	IconButton loop{ui::IconId::loop, "Loop the gold range of the ruler", IconButton::Behaviour::toggle};
	IconButton ghosts{ui::IconId::ghost, "Show the notes and the other curves behind", IconButton::Behaviour::toggle};
	IconButton followHead{ui::IconId::crosshair, "Follow the playhead", IconButton::Behaviour::toggle};
	IconButton fit{ui::IconId::cornersOut, "Show the whole phrase"};
	IconButton tall{ui::IconId::caretUp, "Taller editor", IconButton::Behaviour::toggle, ui::IconId::caretDown};
	juce::ScrollBar scroll{false};
	juce::VBlankAttachment vblankAttachment;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PhraseEditor)
};

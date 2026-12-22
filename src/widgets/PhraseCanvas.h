// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>
#include <optional>
#include "../core/EditHistory.h"
#include "../models/PhraseClip.hpp"
#include "../models/PhraseFrame.hpp"
#include "../models/PhraseView.hpp"
#include "../models/SequencerData.h"
#include "../models/ui.hpp"

// The drawing board of the phrase editor: a loop strip, a ruler, and the notes or one curve. Every gesture of the
// mouse is a single step of the undo history. Refreshed by VBlankAttachment.
class PhraseCanvas : public juce::Component, public juce::SettableTooltipClient
{
public:
	PhraseCanvas(instrument::SequencerData &data, instrument::EditHistory &history);

	void show(int pattern, int track, instrument::PhraseView view, juce::Colour colour);
	const instrument::PhraseView &view() const { return shown; }
	void setLane(int lane);
	void setView(double start, double end);
	void fit();

	double snap = instrument::SEQ_STEP_IN_QUARTERS; // quarter notes, 0: free
	bool recording = false;
	bool pencil = false, ghosts = true, followPlayhead = true;

	// Changes the phrase as one step of the history.
	void edit(const std::function<void(instrument::Phrase &)> &change);
	instrument::Phrase phrase() const { return data.phrases.edit(pattern, track); }

	// The stretch an operation applies to: the selection, or the whole phrase.
	std::pair<double, double> stretch() const;

	std::function<void()> onChange;								   // the view or the phrase changed
	std::function<void(const juce::String &)> onReadout;		   // what stands under the pointer
	std::function<juce::String(int target, float travel)> describe; // a knob's value in words
	std::function<void(juce::PopupMenu &)> extendMenu;			   // more entries for the right click

	void paint(juce::Graphics &g) override;
	void resized() override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;
	void mouseMove(const juce::MouseEvent &e) override;
	void mouseExit(const juce::MouseEvent &e) override;
	void mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &wheel) override;
	bool keyPressed(const juce::KeyPress &key) override;

private:
	enum class Drag
	{
		none,
		select,
		point,
		group,
		bend,
		noteStart,
		noteEnd,
		velocity,
		draw,
		loopStart,
		loopEnd,
		loopMove,
		pan
	};
	enum MenuItem
	{
		ADD = 1,
		REMOVE,
		STRAIGHTEN,
		SPLIT,
		CUT,
		COPY,
		COPY_ALL,
		PASTE,
		DUPLICATE,
		DUPLICATE_ALL,
		DELETE,
		SELECT_ALL,
		LOOP_SELECTION,
		ZOOM_SELECTION,
		FIT
	};

	bool onNotes() const { return shown.lane == instrument::NOTE_LANE; }
	bool isSwitch() const;
	double snapped(double time, const juce::ModifierKeys &mods) const;
	std::optional<std::size_t> pointAt(const instrument::Phrase &p, juce::Point<float> position) const;
	std::optional<std::size_t> noteAt(const instrument::Phrase &p, juce::Point<float> position) const;
	bool nearCurve(const instrument::Phrase &p, juce::Point<float> position) const;
	bool inSelection(double time) const { return shown.hasSelection() && time >= shown.selectionStart && time < shown.selectionEnd; }
	Drag dragAt(const instrument::Phrase &p, const juce::MouseEvent &e) const;
	void beginDrag(const juce::MouseEvent &e);
	void addPoint(instrument::Phrase &p, juce::Point<float> position, const juce::ModifierKeys &mods);
	void addNote(instrument::Phrase &p, juce::Point<float> position, const juce::ModifierKeys &mods);
	void drawTo(juce::Point<float> position);
	void publish(instrument::Phrase p);
	void run(int item, juce::Point<float> position);
	void showMenu(juce::Point<float> position);
	void copySelection(instrument::PhraseLanes lanes);
	void duplicate(instrument::PhraseLanes lanes);
	void refresh();
	void fitPitch();
	void readout(juce::Point<float> position);
	void changed();

	instrument::SequencerData &data;
	instrument::EditHistory &edits;
	int pattern = 0, track = 0;
	instrument::PhraseView shown;
	juce::Colour colour;
	const ui::Palette &palette = ui::palette();
	ui::PhraseFrame frame;
	juce::Rectangle<float> loopStrip, ruler;

	// The gesture in progress: every move starts again from the phrase as it was when the button went down.
	Drag drag = Drag::none;
	instrument::Phrase origin;
	std::size_t grabbed = 0;
	double grabTime = 0.0;
	juce::Point<float> grab;
	bool moved = false, editing = false;
	instrument::Phrase::Curve stroke;

	instrument::PhraseClip clipboard;
	instrument::PhraseBank::Shared drawn;
	double drawnPlayhead = -1.0;
	juce::VBlankAttachment vblankAttachment;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PhraseCanvas)
};

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "DockGrip.h"
#include "IconButton.h"
#include "PhraseCurve.h"
#include "PhraseCurveHead.h"
#include "TrackKnobs.h"
#include "UiContext.h"
#include "Wheel.h"

// The curves of a phrase, one under the other below its notes, each folded down to a line or open, as tall as its upper edge was pulled. The last line always adds
// another one; all of them can be put away at once.
class CurveRack final : public juce::Component, public juce::SettableTooltipClient
{
public:
	CurveRack(UiContext &context, PhraseSheet &sheet, const TrackKnobs &knobs);

	void open();			// another phrase: what it has is listed again
	void follow();			// the sheet changed
	void advance();			// once per refresh
	void bring(int target); // a knob in the hand: its curve comes first
	void add(int target);	// and stays, even with nothing drawn
	bool act(int target, instrument::ClipAct act); // on this curve, if it is there
	int heightIn(int boards); // px it takes of what it shares with the notes
	juce::PopupMenu choices() const; // the knobs that can have a curve
	const std::vector<int> &listed() const { return shown; }
	bool isFolded(int target) const;
	void fold(int target, bool on);
	void hide(bool on);

	std::function<void()> onHeight; // it asks for another
	std::function<void()> onTake;	// a curve is about to be pulled
	std::function<void(int px)> onRoom; // it needs the panel this much taller than when it was taken
	std::function<void(const juce::String &)> onReadout;

	static constexpr int HEAD = 128; // px on the left, before time starts

	void paint(juce::Graphics &g) override;
	void resized() override;
	void mouseUp(const juce::MouseEvent &e) override;
	void mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &wheel) override;

private:
	struct Lane
	{
		std::unique_ptr<PhraseCurve> board;
		std::unique_ptr<PhraseCurveHead> head;
		std::unique_ptr<DockGrip> edge;
	};
	bool isHidden() const { return ui.view.curvesHidden.load(); }
	std::atomic<int> &folds() const { return ui.view.foldedCurves[static_cast<std::size_t>(sheet.getTrack())]; }
	std::atomic<int> &chosen(int target) const { return ui.view.curveHeights[static_cast<std::size_t>(sheet.getTrack())][static_cast<std::size_t>(target)]; }
	std::vector<int> share(int room) const; // px of each line
	void take();						// the edge of a curve comes in the hand
	void pull(int target, int px);
	void restoreHeights();
	void changeHeight();
	void list();
	void place();
	Lane makeLane();
	void remove(int target);
	void forget(int target); // an empty one leaves
	void chooseTarget();
	void fillShapes(juce::PopupMenu &menu, int target) const;
	void chooseShape(int target, juce::Component &from);
	void applyShape(int target, int index);
	juce::Rectangle<int> foot() const { return getLocalBounds().removeFromBottom(FOOT); }

	static constexpr int FOOT = 28, FOLDED = 22, EDGE = 8, LEAST = 56, MOST = 90; // px

	UiContext &ui;
	PhraseSheet &sheet;
	const TrackKnobs &knobs;
	std::vector<Lane> lanes; // made as they are needed, in the order they are seen
	std::vector<int> shown;	 // the knobs, from the top
	instrument::PhraseLanes asked;
	std::array<instrument::ControlView, instrument::LfoRateBase> known;
	std::size_t first = 0, seen = 0; // the first line, and how many there is room for
	int shared = 0, sharedThen = 0;	 // px, with the notes: now, and when an edge was taken
	bool widened = false;			 // the panel, since then
	std::vector<int> taken;			 // the lines as they were when an edge was taken
	IconButton plus, away;
	Wheel turns;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CurveRack)
};

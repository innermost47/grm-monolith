// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <memory>
#include <vector>
#include "core/sequencer/tracks/OpenTracks.h"
#include "widgets/sequencer/steps/StepSheet.h"
#include "widgets/sequencer/tracks/TrackLane.h"
#include "widgets/sequencer/tracks/TrackLine.h"

// The tracks of the sequencer, one under the other, each open or folded on a line. They scroll when there is no room for all of them.
class TrackStack final : public juce::Component, private juce::ComponentListener
{
public:
	TrackStack(UiContext &context, StepSheet &shared);

	~TrackStack() override { rows.removeComponentListener(this); }

	static constexpr int COUNT = instrument::place::SEATED;
	static int heightFor(int open, int lane, int line); // px, of them all

	TrackLane &lane(int module) { return *lanes[static_cast<std::size_t>(module)]; }
	void setFraming(bool on);
	void act(instrument::ClipAct act); // on the track that is worked on: on its page, or on all of it when it is folded
	void setDetailed(int module);	   // that one alone, -1 for all of them
	int openCount() const { return folds.count(); }
	void foldAll(bool fold);
	bool follow(); // the module was chosen elsewhere, or a session came: they must be placed again
	void reveal(int module);

	std::function<void(int module, int target)> onPhrase;
	std::function<void()> onFold; // they want another height

	void arrange();
	void resized() override { arrange(); }
	void mouseDown(const juce::MouseEvent &e) override; // on an open track, or on what it holds

private:
	void componentMovedOrResized(juce::Component &, bool moved, bool) override;
	bool arranging = false;
	void fold(int module, bool folded);
	void placeAgain(int seen);
	void choose(int module); // from here: nothing moves
	unsigned wanted() const { return detailed >= 0 ? 1u << detailed : folds.open(); }

	UiContext &ui;
	StepSheet &steps;
	instrument::OpenTracks folds;
	juce::Component rows;
	juce::Viewport scroll;
	std::vector<std::unique_ptr<TrackLane>> lanes;
	std::vector<std::unique_ptr<TrackLine>> lines;
	int detailed = -1, chosen;
	unsigned placed = 0; // those that are shown open
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrackStack)
};

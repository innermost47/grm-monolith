// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/sequencer/tracks/TrackStack.h"

namespace
{
	constexpr int LEAST_LANE = 66, LINE = 34, LEAST_LINE = 26, GAP = 6, BAR = 10; // px
}

int TrackStack::heightFor(int open, int lane, int line) { return open * lane + (COUNT - open) * line + (COUNT - 1) * GAP; }

TrackStack::TrackStack(UiContext &context, StepSheet &shared) : ui(context), steps(shared), folds(context.view.openTracks, context.view.module, COUNT), chosen(context.view.module.load())
{
	setName("Tracks");
	steps.touch(chosen); // the clipboard acts on it
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
	{
		lanes.push_back(std::make_unique<TrackLane>(ui, m, steps));
		auto &open = *lanes.back();
		open.onPhrase = [this, m](int target)
		{
			choose(m);
			if (onPhrase)
				onPhrase(m, target);
		};
		open.onFold = [this, m] { fold(m, true); };
		open.addMouseListener(this, true);
		rows.addChildComponent(open);
		lines.push_back(std::make_unique<TrackLine>(ui, m, steps));
		auto &line = *lines.back();
		line.onOpen = [this, m]
		{
			choose(m);
			fold(m, false);
		};
		line.onChoose = [this, m] { choose(m); };
		line.onPhrase = [&open] { open.onPhrase(instrument::NOTE_LANE); };
		line.getGlance().onWrite = [this, m](int step) { lane(m).getLoop().showStep(step); }; // the bar that is seen once it is open
		rows.addChildComponent(line);
	}
	rows.addComponentListener(this);
	scroll.setViewedComponent(&rows, false);
	scroll.setScrollBarsShown(true, false);
	scroll.setScrollBarThickness(BAR);
	scroll.setScrollOnDragMode(juce::Viewport::ScrollOnDragMode::never); // a drag writes
	scroll.setWantsKeyboardFocus(false);
	addAndMakeVisible(scroll);
}

void TrackStack::setFraming(bool on)
{
	for (auto &one : lanes)
		one->setFraming(on);
}

void TrackStack::act(instrument::ClipAct wanted)
{
	using instrument::ClipAct;
	auto &track = lane(chosen);
	if (track.isVisible())
		track.act(wanted);
	else if (wanted != ClipAct::SelectAll && wanted != ClipAct::Delete) // nothing goes that is not seen to be selected
		track.actOn(wanted, true);
}

void TrackStack::setDetailed(int module) { detailed = module; }

void TrackStack::choose(int module)
{
	if (chosen == module && ui.view.module.load() == module)
		return;
	folds.hold();
	ui.view.module.store(chosen = module); // every view shows the module that is worked on
	steps.touch(module);
}

void TrackStack::mouseDown(const juce::MouseEvent &e)
{
	for (int m = 0; m < COUNT; ++m)
		if (e.eventComponent != nullptr && lane(m).choosesBy(*e.eventComponent))
			return choose(m);
}

void TrackStack::fold(int module, bool folded)
{
	folds.set(module, !folded);
	placeAgain(module);
	auto &shown = folded ? static_cast<juce::Component &>(*lines[static_cast<std::size_t>(module)]) : lane(module);
	if (shown.isShowing())
		shown.grabKeyboardFocus(); // what had it may just have gone
}

void TrackStack::foldAll(bool folded)
{
	folds.setAll(!folded);
	placeAgain(chosen);
}

void TrackStack::placeAgain(int seen)
{
	if (!folds.isOpen(steps.getTrack()))
		steps.clear(); // out of sight, they are not selected any more
	if (onFold)
		onFold();
	arrange(); // their height may be the same as before
	reveal(seen);
}

bool TrackStack::follow()
{
	if (const int now = ui.view.module.load(); std::exchange(chosen, now) != now)
	{
		steps.touch(now);
		if (!ui.visiting) // it gives the module back when it leaves
			folds.follow();
		return true;
	}
	return wanted() != placed;
}

void TrackStack::reveal(int module)
{
	const auto &track = lane(module).isVisible() ? static_cast<const juce::Component &>(lane(module)) : *lines[static_cast<std::size_t>(module)];
	const int top = scroll.getViewPositionY(), room = scroll.getViewHeight();
	if (track.getY() < top || track.getHeight() > room)
		scroll.setViewPosition(0, track.getY());
	else if (track.getBottom() > top + room)
		scroll.setViewPosition(0, track.getBottom() - room);
}

void TrackStack::componentMovedOrResized(juce::Component &, bool moved, bool)
{
	if (moved && !arranging && detailed < 0 && !ui.visiting)
		ui.view.trackScroll.store(-rows.getY());
}

void TrackStack::arrange()
{
	placed = wanted();
	if (getWidth() <= 0 || getHeight() <= 0)
		return;
	const bool all = detailed < 0;
	const int open = all ? folds.count() : 1, folded = all ? COUNT - open : 0, gaps = all ? (COUNT - 1) * GAP : 0, room = getHeight() - gaps;
	// The open ones share what the lines leave; with none, the lines have it all.
	const int line = folded == 0 ? 0 : open == 0 ? juce::jmax(LEAST_LINE, room / folded) : juce::jlimit(LEAST_LINE, LINE, (room - open * LEAST_LANE) / folded);
	const int tall = open == 0 ? 0 : juce::jmax(all ? LEAST_LANE : 0, (room - folded * line) / open);
	const int whole = open * tall + folded * line + gaps;
	const juce::ScopedValueSetter<bool> layout(arranging, true);
	scroll.setBounds(getLocalBounds());
	rows.setSize(getWidth() - (whole > getHeight() ? BAR : 0), juce::jmax(whole, getHeight()));
	scroll.setViewPosition(0, all ? ui.view.trackScroll.load() : 0);
	int y = 0;
	for (int m = 0; m < COUNT; ++m)
	{
		auto &wide = lane(m);
		auto &brief = *lines[static_cast<std::size_t>(m)];
		const bool here = (placed >> m & 1u) != 0;
		wide.setDetailed(m == detailed);
		wide.setVisible(here);
		brief.setVisible(all && !here);
		if (!here && !all)
			continue;
		const int height = here ? tall : line;
		(here ? static_cast<juce::Component &>(wide) : brief).setBounds(0, y, rows.getWidth(), height);
		y += height + GAP;
	}
}

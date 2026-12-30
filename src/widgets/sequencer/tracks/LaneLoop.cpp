// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/sequencer/tracks/LaneLoop.h"
#include <cmath>
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"
#include "core/sequencer/PatternHold.h"
#include "core/sequencer/tracks/TrackBars.h"
#include "style/MenuPlace.h"

using instrument::TrackBars;

namespace
{
	constexpr int GAP = 2, BUTTON = 18, DIAL = 56, TOP = 5;
	enum Item { Repeat = 1, Remove, Copy, Cut, Paste, Duplicate, CopyAll, Length }; // then a line for each length
}

LaneLoop::LaneLoop(UiContext &context, int t, LanePhrase &written)
	: ui(context), data(context.processor.getSequencerData()), track(t), phrase(written), dial(context, t),
	  less(ui::IconId::minus, "One bar less, on this track alone. Its music comes back when the track grows."), more(ui::IconId::plus, "One bar more, on this track alone"),
	  previous(ui::IconId::caretLeft, "Previous page"), next(ui::IconId::caretRight, "Next page")
{
	const juce::String prefix(instrument::ParameterRegistry::modulePrefix(track));
	setName(prefix + "loop");
	dial.setName(prefix + "loop_dial");
	less.setName(prefix + "bar_less");
	more.setName(prefix + "bar_more");
	previous.setName(prefix + "page_previous");
	next.setName(prefix + "page_next");
	dial.onPick = [this](double share) { pick(share); };
	dial.onTurn = [this](int way) { turn(way); };
	dial.onMenu = [this] { showMenu(); };
	less.onClick = [this] { lengthen(-1); };
	more.onClick = [this] { lengthen(1); };
	previous.onClick = [this] { turn(-1); };
	next.onClick = [this] { turn(1); };
	for (auto *child : std::initializer_list<juce::Component *>{&dial, &less, &more, &previous, &next})
		addAndMakeVisible(child);
	grid = data.trackGrid(track);
	ui.frames.add(this);
}

LaneLoop::~LaneLoop() { ui.frames.remove(this); }

void LaneLoop::setLoops(bool wanted)
{
	if (std::exchange(loops, wanted) == wanted)
		return;
	setInterceptsMouseClicks(loops, loops);
	for (auto *button : {&less, &more, &previous, &next})
		button->setVisible(loops);
}

void LaneLoop::showStep(int step)
{
	grid = data.trackGrid(track); // it may just have been made longer
	firstStep = grid.pageStart(grid.pageOf(juce::jlimit(0, grid.count() - 1, step)));
	if (onChange)
		onChange();
}

instrument::LoopFace LaneLoop::phraseFace() const
{
	const auto &sheet = phrase.getSheet();
	const double length = juce::jmax(instrument::PHRASE_MIN_QUARTERS, sheet.drawn().length), bar = sheet.grid().barQuarters(), at = sheet.playhead();
	const int bars = juce::jmax(1, static_cast<int>(std::ceil(length / bar - 1e-6)));
	const double here = at >= 0.0 ? at : sheet.view().start;
	return {bars, juce::jlimit(1, bars, static_cast<int>(here / bar + 1e-6) + 1), bars, juce::jlimit(0.0, 1.0, sheet.view().start / length), juce::jlimit(0.0, 1.0, sheet.view().end / length), at >= 0.0 ? at / length : -1.0};
}

instrument::LoopFace LaneLoop::stepsFace(int step) const
{
	const double count = grid.count();
	return {grid.pageCount(), grid.barOf(firstStep) + 1, grid.barCount(), firstStep / count, end() / count, step >= 0 ? (step + 1) / count : -1.0};
}

void LaneLoop::frame(double)
{
	if (!loops)
		return dial.show({0});
	const auto now = data.trackGrid(track);
	const auto pattern = data.shown(track);
	if (const bool another = std::exchange(shown, pattern) != pattern; another || now != grid)
	{
		grid = now;
		showStep(another ? 0 : firstStep);
	}
	const int place = data.hears(pattern) ? data.stepOf(track) : -1, step = place < grid.count() ? place : -1;
	const int page = step >= 0 ? grid.pageOf(step) : -1;
	if (std::exchange(playing, page) != page && page >= 0 && ui.view.pagesFollow.load() && !juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown() && grid.pageStart(page) != firstStep)
		showStep(step);
	const bool written = playsPhrase();
	const auto face = written ? phraseFace() : stepsFace(step);
	dial.show(face);
	previous.setEnabled(face.parts > 1 && face.from > 0.0);
	next.setEnabled(face.parts > 1 && face.to < 1.0);
	less.setEnabled(face.bars > 1);
	more.setEnabled(written ? (face.bars + 1) * now.barQuarters() <= instrument::PHRASE_MAX_QUARTERS : face.bars < now.mostBars());
	dial.setTooltip("Bar " + juce::String(face.bar) + " of " + juce::String(face.bars) + ". A click round the ring, or the wheel, goes to another" +
		". Right-click: copy, cut, paste or duplicate" + (written ? "." : ", repeat or remove it."));
}

void LaneLoop::pick(double share)
{
	if (!playsPhrase())
		return showStep(static_cast<int>(share * grid.count()));
	const auto &face = dial.shown();
	phrase.look(static_cast<int>(share * face.bars) * phrase.getSheet().grid().barQuarters());
}

void LaneLoop::turn(int way)
{
	if (playsPhrase())
		return phrase.look(phrase.getSheet().view().start + way * phrase.getSheet().grid().barQuarters());
	showStep(grid.pageStart(juce::jlimit(0, grid.pageCount() - 1, grid.pageOf(firstStep) + way)));
}

void LaneLoop::lengthen(int bars)
{
	if (playsPhrase())
		return phrase.setLength((phraseFace().bars + bars) * phrase.getSheet().grid().barQuarters());
	edit([&]
	{
		TrackBars::set(data, track, TrackBars::count(data, track) + bars);
		return bars > 0 ? TrackBars::count(data, track) - 1 : grid.barOf(firstStep);
	});
}

void LaneLoop::edit(const std::function<int()> &change)
{
	ui.processor.edits().beginSequence();
	const int bar = change();
	ui.processor.edits().endSequence();
	grid = data.trackGrid(track);
	showStep(bar * grid.barSteps());
}

void LaneLoop::addClipItems(juce::PopupMenu &menu) const
{
	menu.addSectionHeader("What is in sight");
	menu.addItem(Copy, "Copy");
	menu.addItem(Cut, "Cut");
	menu.addItem(Paste, "Paste over it", canPaste && canPaste());
	menu.addItem(Duplicate, "Duplicate right after");
	menu.addItem(CopyAll, "Copy the whole sequence");
}

bool LaneLoop::runClip(int item)
{
	using instrument::ClipAct;
	if (item < Copy || item > CopyAll)
		return false;
	if (onClip)
		onClip(item == Cut ? ClipAct::Cut : item == Paste ? ClipAct::Paste : item == Duplicate ? ClipAct::Duplicate : ClipAct::Copy, item == CopyAll);
	return true;
}

void LaneLoop::showMenu()
{
	const auto hold = std::make_shared<instrument::PatternHold>(data, track);
	if (playsPhrase())
	{
		juce::PopupMenu menu;
		addClipItems(menu);
		return menu.showMenuAsync(ui::menuOptions(dial), [self = juce::Component::SafePointer<LaneLoop>(this), hold](int result)
		{
			if (self != nullptr)
				self->runClip(result);
		});
	}
	const int bar = grid.barOf(firstStep), bars = grid.barCount(), most = grid.mostBars();
	juce::PopupMenu menu;
	menu.addSectionHeader("Bar " + juce::String(bar + 1) + " of " + juce::String(bars));
	menu.addItem(Repeat, "Repeat it after itself", bars < most);
	menu.addItem(Remove, "Remove it", bars > 1);
	addClipItems(menu);
	menu.addSectionHeader("Length of the track");
	for (int b = 1; b <= most; ++b)
		menu.addItem(Length + b, juce::String(b) + (b > 1 ? " bars" : " bar"), true, b == bars);
	menu.showMenuAsync(ui::choiceOptions(dial, menu), [self = juce::Component::SafePointer<LaneLoop>(this), bar, hold](int result)
	{
		if (self == nullptr || result == 0)
			return;
		if (result > Length)
			return self->lengthen(result - Length - self->grid.barCount());
		if (self->runClip(result))
			return;
		if (result == Repeat)
			return self->edit([&] { return TrackBars::repeat(self->data, self->track, bar); });
		if (result == Remove)
			self->edit([&]
			{
				TrackBars::remove(self->data, self->track, bar);
				return juce::jmin(bar, TrackBars::count(self->data, self->track) - 1);
			});
	});
}

void LaneLoop::resized()
{
	const int button = juce::jlimit(0, BUTTON, (getHeight() - 2 * GAP) / 3);
	const int room = getHeight() - 2 * (button + GAP);
	const int side = juce::jlimit(0, DIAL, juce::jmin(getWidth(), room));
	auto area = getLocalBounds().withTrimmedTop(juce::jlimit(0, TOP, room - side));
	dial.setBounds(area.removeFromTop(side).withSizeKeepingCentre(side, side));
	const auto placeRow = [&](IconButton &left, IconButton &right)
	{
		area.removeFromTop(GAP);
		auto row = area.removeFromTop(button).withSizeKeepingCentre(2 * BUTTON + GAP, button);
		left.setBounds(row.removeFromLeft(BUTTON));
		right.setBounds(row.removeFromRight(BUTTON));
	};
	placeRow(less, more);
	placeRow(previous, next);
}

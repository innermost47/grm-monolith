// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "SequencerDock.h"
#include "ClipKeys.h"
#include "Deletion.h"
#include "RollChoice.h"
#include "../PluginProcessor.h"
#include "../core/ParameterRegistry.h"

namespace
{
	constexpr int HEADER = 48, GAP = 8, COLUMNS = 2, LANE = 108, TIGHT_LANE = 82, LEAST_LANE = 66, PHRASE_HEIGHT = 430, TIGHT_PHRASE = 330, LEAST_PHRASE = 240, DETAIL = 350, TIGHT_DETAIL = 290, LEAST_DETAIL = 230, FOLLOW = 78;
	constexpr int ROOMY_VIEW = 480; // px: with less, a view makes itself small and so do the lanes
	constexpr int ROWS = (instrument::NUM_MODULES + COLUMNS - 1) / COLUMNS;
	constexpr int lanesHeight(int lane) { return HEADER + ROWS * (lane + GAP) + GAP; }
}

SequencerDock::SequencerDock(UiContext &context)
	: DockedPanel("Sequencer dock", context.view.sequencer), ui(context), data(context.processor.getSequencerData()), patterns(context),
	  whole(ui::IconId::viewOverview, "Every track, or the one of this module in detail", IconButton::Behaviour::toggle),
	  dice(ui::IconId::stepsDice, "Random steps on every track"), eraser(ui::IconId::eraser, "Clear every track"),
	  heard(ui::IconId::speakerSlash, "Hear the notes as they are written: in the steps, in every roll, in the cycle of a tanpura. Off, they are written in silence.", IconButton::Behaviour::toggle, ui::IconId::speakerHigh),
	  steps(data, context.processor.edits()), phraseEditor(context, [this](int track, int target) { return lane(track).control(target); }, steps.clipboard.phrase)
{
	addAndMakeVisible(patterns);
	patterns.onPatternsChanged = [this]
	{
		ui.processor.syncPatternSound();
		repaint();
	};
	const auto change = [this](void (instrument::SequencerData::*act)())
	{
		ui.processor.edits().beginSequence();
		(data.*act)();
		ui.processor.edits().endSequence();
		repaint();
	};
	dice.setName("random_all");
	eraser.setName("clear_all");
	dice.onClick = [change] { change(&instrument::SequencerData::randomizeAll); };
	eraser.onClick = [this, change] { Deletion::ask(ui, *this, "Clear every track", "Clear the steps of the four tracks of this pattern?" + juce::String(Deletion::UNDO), [change] { change(&instrument::SequencerData::clearAll); }, "Clear"); };
	whole.setName("Every track");
	whole.setToggleState(!ui.view.trackDetail.load(), juce::dontSendNotification);
	whole.onClick = [this] { ui.view.trackDetail.store(!whole.getToggleState()); };
	addChildComponent(whole);
	heard.setName("Hear notes");
	heard.setToggleState(ui.view.notesHeard.load(), juce::dontSendNotification);
	heard.onClick = [this] { ui.view.notesHeard.store(heard.getToggleState()); };
	addAndMakeVisible(heard);
	follow.setName("Lanes follow");
	follow.setTooltip("The bars, the phrases and the roll go where the playhead is. Off, they stay where they are left.");
	follow.setClickingTogglesState(true);
	follow.setToggleState(ui.view.pagesFollow.load(), juce::dontSendNotification);
	follow.onClick = [this] { ui.view.pagesFollow.store(follow.getToggleState()); };
	addAndMakeVisible(follow);
	steps.confirm = Deletion::asking(ui, *this);
	steps.onChange = [this]
	{
		for (auto &one : lanes)
			one->repaint();
	};
	clips.onAct = [this](instrument::ClipAct wanted) { act(wanted); };
	clips.onFrame = [this](bool on)
	{
		steps.framing = on;
		phraseEditor.setFraming(on);
		for (auto &one : lanes)
			one->setFraming(on);
	};
	addAndMakeVisible(clips);
	addAndMakeVisible(dice);
	addAndMakeVisible(eraser);
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
	{
		lanes.push_back(std::make_unique<TrackLane>(ui, m, steps));
		lanes.back()->addMouseListener(this, true);
		lanes.back()->onPhrase = [this, m](int target)
		{
			ui.view.module.store(m);
			phraseEditor.open(m, target);
		};
		addAndMakeVisible(*lanes.back());
	}
	addChildComponent(phraseEditor);
	phraseEditor.onClose = [this]
	{
		rollReturns = false;
		if (onHeightChange)
			onHeightChange();
		repaint();
	};
	phraseEditor.onResize = [this]
	{
		if (onHeightChange)
			onHeightChange();
	};
	// A curve that needs more than the notes can give pulls the edge of the panel with its own.
	phraseEditor.getCurves().onTake = [this] { if (getEdge().onTake) getEdge().onTake(); };
	phraseEditor.getCurves().onRoom = [this](int px) { if (getEdge().onPull) getEdge().onPull(px); };
	ui.frames.add(this);
}

SequencerDock::~SequencerDock() { ui.frames.remove(this); }

int SequencerDock::wantedTrack() const { return inFocus() && ui.view.trackDetail.load() ? ui.view.module.load() : -1; }

void SequencerDock::act(instrument::ClipAct wanted) { phraseEditor.isOpen() ? phraseEditor.act(wanted) : lane(touchedTrack()).act(wanted); }

bool SequencerDock::keyPressed(const juce::KeyPress &key)
{
	if (const auto wanted = clipActOf(key))
	{
		act(*wanted);
		return true;
	}
	if (!key.isKeyCode(juce::KeyPress::escapeKey) || phraseEditor.isOpen() || !steps.hasSelection())
		return false;
	steps.clear();
	return true;
}

void SequencerDock::mouseDown(const juce::MouseEvent &e)
{
	for (int m = 0; m < static_cast<int>(lanes.size()); ++m)
		if (lanes[static_cast<size_t>(m)].get() == e.eventComponent || lanes[static_cast<size_t>(m)]->isParentOf(e.eventComponent))
		{
			steps.touch(m);
			ui.view.module.store(m); // every view shows the module that is worked on
		}
}

// In Focus, the roll is that of its module. A module that plays its steps shows them, and the roll comes back with the next one
// that has it.
void SequencerDock::followFocus()
{
	if (ui.visiting)
		return;
	const int now = ui.view.module.load();
	rollReturns &= inFocus();
	if (!inFocus() || (phraseEditor.isOpen() ? phraseEditor.openedTrack() == now : !rollReturns))
		return;
	if (RollChoice::of(ui, now) != instrument::RollKind::Steps)
	{
		rollReturns = false;
		phraseEditor.open(now);
	}
	else if (phraseEditor.isOpen())
	{
		phraseEditor.close();
		rollReturns = true;
	}
}

void SequencerDock::frame(double)
{
	followFocus();
	if (const int now = ui.view.module.load(); std::exchange(focused, now) != now)
		steps.touch(now);
	clips.showTrack(phraseEditor.isOpen() ? phraseEditor.openedTrack() : touchedTrack());
	clips.allow(RollChoice::of(ui, phraseEditor.isOpen() ? phraseEditor.openedTrack() : touchedTrack()) != instrument::RollKind::Strings, phraseEditor.isOpen() ? steps.clipboard.phrase.length > 0.0 : lane(touchedTrack()).canPaste());
	const int before = detailed;
	if (wantedTrack() == before && inFocus() == whole.isVisible())
		return;
	resized();
	if ((before >= 0) != (detailed >= 0) && onHeightChange)
		onHeightChange();
}

int SequencerDock::preferredHeight(bool tight) const
{
	if (holdsPhrase())
		return tight ? TIGHT_PHRASE : PHRASE_HEIGHT;
	if (wantedTrack() >= 0)
		return tight ? TIGHT_DETAIL : DETAIL;
	return lanesHeight(tight ? TIGHT_LANE : LANE);
}

int SequencerDock::usualHeight(int shared, int) const { return preferredHeight(shared - preferredHeight(false) < ROOMY_VIEW); }

int SequencerDock::leastHeight() const { return holdsPhrase() ? LEAST_PHRASE : wantedTrack() >= 0 ? LEAST_DETAIL : lanesHeight(LEAST_LANE); }

std::atomic<int> &SequencerDock::chosenHeight() const { return holdsPhrase() ? ui.view.phraseHeight : wantedTrack() >= 0 ? ui.view.detailHeight : ui.view.stepsHeight; }

void SequencerDock::touched(const juce::String &parameterId)
{
	if (!phraseEditor.isOpen())
		return;
	const auto prefix = juce::String(instrument::ParameterRegistry::modulePrefix(phraseEditor.openedTrack()));
	if (!parameterId.startsWith(prefix))
		return;
	for (int t = instrument::LfoNone + 1; t < instrument::LfoRateBase; ++t)
		if (parameterId == prefix + juce::String(instrument::ParameterRegistry::lfoTargetSuffix(t)))
			return phraseEditor.showCurve(t);
}

void SequencerDock::patternChanged()
{
	patterns.showSelectedBank();
	repaint();
}

void SequencerDock::paint(juce::Graphics &g)
{
	ui::drawPanelFrame(g, getLocalBounds().toFloat());
	g.setColour(juce::Colour(ui::palette().gold));
	g.setFont(juce::FontOptions(17.0f, juce::Font::bold));
	g.drawText("Patterns", 14, 0, 80, HEADER, juce::Justification::centredLeft);
}

void SequencerDock::resized()
{
	detailed = wantedTrack();
	whole.setVisible(inFocus());
	auto area = getLocalBounds().reduced(12, 0);
	auto header = area.removeFromTop(HEADER).reduced(0, 7);
	header.removeFromLeft(84);
	const auto right = [&header](juce::Component &button, int width)
	{
		if (!button.isVisible())
			return;
		button.setBounds(header.removeFromRight(width));
		header.removeFromRight(6);
	};
	for (auto *button : {&eraser, &dice, &whole})
		right(*button, header.getHeight());
	right(follow, FOLLOW);
	right(heard, header.getHeight());
	right(clips, ClipTools::widthFor(header.getHeight()));
	header.removeFromRight(4);
	patterns.setBounds(header);
	area.removeFromBottom(GAP);
	phraseEditor.setBounds(area);
	const bool open = phraseEditor.isOpen();
	const int height = (area.getHeight() - (ROWS - 1) * GAP) / ROWS, width = (area.getWidth() - (COLUMNS - 1) * GAP) / COLUMNS;
	for (int m = 0; m < static_cast<int>(lanes.size()); ++m)
	{
		auto &one = *lanes[static_cast<size_t>(m)];
		one.setDetailed(m == detailed);
		one.setVisible(!open && (detailed < 0 || m == detailed));
		if (m == detailed)
			one.setBounds(area);
		else
			one.setBounds(area.getX() + (m % COLUMNS) * (width + GAP), area.getY() + (m / COLUMNS) * (height + GAP), width, height);
	}
}

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "SequencerDock.h"
#include "../PluginProcessor.h"
#include "../core/ParameterRegistry.h"

namespace
{
	constexpr int HEADER = 48, GAP = 8, COLUMNS = 2, LANE = 98, TIGHT_LANE = 72, LEAST_LANE = 56, PHRASE_HEIGHT = 430, TIGHT_PHRASE = 330, LEAST_PHRASE = 240;
	constexpr int ROOMY_VIEW = 480; // px: with less, a view makes itself small and so do the lanes
	constexpr int ROWS = (instrument::NUM_MODULES + COLUMNS - 1) / COLUMNS;
	constexpr int lanesHeight(int lane) { return HEADER + ROWS * (lane + GAP) + GAP; }
}

SequencerDock::SequencerDock(UiContext &context)
	: DockedPanel("Sequencer dock", context.view.sequencer), ui(context), data(context.processor.getSequencerData()), patterns(context),
	  dice(ui::IconId::stepsDice, "Random steps on every track"), eraser(ui::IconId::eraser, "Clear every track"),
	  phraseEditor(context, [this](int track, int target) { return lane(track).control(target); })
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
	eraser.onClick = [change] { change(&instrument::SequencerData::clearAll); };
	page.setTooltip("Next page of this bar");
	page.onClick = [this]
	{
		first = grid.pageEnd(first) == grid.count() ? 0 : grid.pageEnd(first);
		refreshGrid();
	};
	addChildComponent(page);
	addAndMakeVisible(dice);
	addAndMakeVisible(eraser);
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
	{
		lanes.push_back(std::make_unique<TrackLane>(ui, m));
		lanes.back()->onPhrase = [this, m] { phraseEditor.open(m); };
		lanes.back()->laneShown = [this, m] { return phraseEditor.laneOf(data.editedPattern.load(), m); };
		addAndMakeVisible(*lanes.back());
	}
	addChildComponent(phraseEditor);
	phraseEditor.onClose = [this]
	{
		if (onHeightChange)
			onHeightChange();
		repaint();
	};
	phraseEditor.onResize = [this]
	{
		if (onHeightChange)
			onHeightChange();
	};
	ui.frames.add(this);
	refreshGrid();
}

SequencerDock::~SequencerDock() { ui.frames.remove(this); }

int SequencerDock::preferredHeight(bool tight) const
{
	if (holdsPhrase())
		return tight ? TIGHT_PHRASE : PHRASE_HEIGHT;
	return lanesHeight(tight ? TIGHT_LANE : LANE);
}

int SequencerDock::usualHeight(int shared, int) const { return preferredHeight(shared - preferredHeight(false) < ROOMY_VIEW); }

int SequencerDock::leastHeight() const { return holdsPhrase() ? LEAST_PHRASE : lanesHeight(LEAST_LANE); }

std::atomic<int> &SequencerDock::chosenHeight() const { return holdsPhrase() ? ui.view.phraseHeight : ui.view.stepsHeight; }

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

void SequencerDock::refreshGrid()
{
	const auto now = data.grid();
	if (now.meter != grid.meter || now.triplets != grid.triplets)
		first = 0;
	grid = now;
	int number = 1, total = 0;
	for (int start = 0; start < grid.count(); start = grid.pageEnd(start))
	{
		++total;
		if (start == first)
			number = total;
	}
	page.setButtonText(juce::String(number) + "/" + juce::String(total));
	page.setVisible(total > 1);
	for (auto &one : lanes)
		one->showSteps(first, grid.pageEnd(first));
	resized();
}

void SequencerDock::frame(double)
{
	const auto now = data.grid();
	const int pattern = data.editedPattern.load();
	if (std::exchange(shownPattern, pattern) != pattern && first != 0)
	{
		first = 0;
		refreshGrid();
	}
	if (now.meter != grid.meter || now.triplets != grid.triplets)
		refreshGrid();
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
	auto area = getLocalBounds().reduced(12, 0);
	auto header = area.removeFromTop(HEADER).reduced(0, 7);
	header.removeFromLeft(84);
	for (auto *button : {&eraser, &dice})
	{
		button->setBounds(header.removeFromRight(header.getHeight()));
		header.removeFromRight(6);
	}
	if (page.isVisible())
	{
		page.setBounds(header.removeFromRight(48));
		header.removeFromRight(6);
	}
	patterns.setBounds(header);
	area.removeFromBottom(GAP);
	phraseEditor.setBounds(area);
	const bool open = phraseEditor.isOpen();
	const int height = (area.getHeight() - (ROWS - 1) * GAP) / ROWS, width = (area.getWidth() - (COLUMNS - 1) * GAP) / COLUMNS;
	for (int m = 0; m < static_cast<int>(lanes.size()); ++m)
	{
		lanes[static_cast<size_t>(m)]->setVisible(!open);
		lanes[static_cast<size_t>(m)]->setBounds(area.getX() + (m % COLUMNS) * (width + GAP), area.getY() + (m / COLUMNS) * (height + GAP), width, height);
	}
}

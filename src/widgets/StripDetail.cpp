// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "StripDetail.h"
#include "../core/BodyConstants.hpp"
#include "../core/ChikariConstants.hpp"
#include "../core/MixerConstants.hpp"
#include "../core/ParameterRegistry.h"
#include "../core/TarabConstants.hpp"
#include "../models/ui.hpp"
#include "../style/Theme.hpp"
#include "ControlCell.h"
#include "KnobTexts.h"
#include "SwitchRow.h"

namespace
{
	constexpr int PAD = 12, HEAD = 34, NAME = 74, BUTTON = 116, GAP = 12, CELL = 96, TALLEST = 118, PICTURE = 210, PICTURE_FROM = 140; // px
	// What the instrument sends before its fader, and from where; then its strings that nobody plays.
	constexpr const char *SUFFIXES[] = {instrument::mixer::GAIN_ID, "distance", "pickup", instrument::body::LISTEN_ID, instrument::tarab::ENABLE_ID, instrument::tarab::LEVEL_ID,
										instrument::tarab::SOLO_ID, instrument::chikari::ENABLE_ID, "board_solo", "lid_closed"};
	juce::Font titleFont() { return juce::FontOptions(17.0f, juce::Font::bold); }
}

StripDetail::StripDetail(UiContext &context) : ui(context)
{
	setName("Strip detail");
	focus.setName("Strip in Focus");
	focus.setTooltip("Open this module in Focus, with all of its knobs");
	focus.onClick = [this] { ui.show(instrument::MainView::Focus, module); };
	addAndMakeVisible(focus);
	ui.frames.add(this);
	carry(ui.view.module.load());
}

StripDetail::~StripDetail() { ui.frames.remove(this); }

void StripDetail::frame(double)
{
	if (isShowing() && module != ui.view.module.load())
		carry(ui.view.module.load());
}

void StripDetail::carry(int wanted)
{
	module = wanted;
	const juce::String prefix(instrument::ParameterRegistry::modulePrefix(module));
	watcher = std::make_unique<ModuleControlWatcher>(ui.state, prefix, [this] { refresh(); });
	name = std::make_unique<InstrumentName>(ui, module);
	disc = std::make_unique<ModuleDisc>(ui, module);
	disc->onClick = focus.onClick;
	addAndMakeVisible(*name);
	addAndMakeVisible(*disc);
	cells.clear();
	for (const char *suffix : SUFFIXES)
	{
		cells.push_back({suffix, makeCell(ui, prefix + suffix, ui::moduleColour(module))});
		if (auto *knob = dynamic_cast<ParamKnob *>(cells.back().control.get()))
			if (const auto text = knobTexts::of(suffix))
				knob->setText(text);
		addChildComponent(*cells.back().control);
	}
	refresh();
}

bool StripDetail::belongs(const std::string &suffix) const
{
	namespace tarab = instrument::tarab;
	if (watcher->bodyOff())
		return false;
	if (suffix == tarab::ENABLE_ID || suffix == instrument::chikari::ENABLE_ID)
		return watcher->hasTarab();
	if (suffix == tarab::LEVEL_ID || suffix == tarab::SOLO_ID)
		return watcher->hasTarab() && ui.state.getRawParameterValue(juce::String(instrument::ParameterRegistry::modulePrefix(module)) + tarab::ENABLE_ID)->load() >= 0.5f;
	if (suffix == instrument::body::LISTEN_ID)
		return watcher->hasBody();
	if (suffix == "board_solo" || suffix == "lid_closed")
		return watcher->isPiano() && !watcher->hasBody(); // of its own table
	return watcher->owns(suffix) && watcher->view(suffix).heard;
}

void StripDetail::refresh()
{
	for (auto &cell : cells)
	{
		cell.control->setView(watcher->view(cell.suffix));
		cell.control->setVisible(belongs(cell.suffix));
	}
	resized();
	repaint();
}

std::vector<ParamControl *> StripDetail::getShown() const
{
	std::vector<ParamControl *> shown;
	for (const auto &cell : cells)
		if (cell.control->isVisible())
			shown.push_back(cell.control.get());
	return shown;
}

void StripDetail::resized()
{
	auto area = getLocalBounds().reduced(PAD, 6);
	auto head = area.removeFromTop(HEAD);
	focus.setBounds(head.removeFromRight(BUTTON).withSizeKeepingCentre(BUTTON, 28));
	name->setBounds(head.withTrimmedLeft(NAME).withTrimmedRight(GAP));
	disc->setVisible(area.getHeight() >= PICTURE_FROM);
	if (disc->isVisible())
	{
		const int side = juce::jmin(PICTURE, area.getHeight());
		disc->setBounds(area.removeFromLeft(side).withSizeKeepingCentre(side, side));
		area.removeFromLeft(GAP);
	}
	std::vector<ParamControl *> knobs;
	SwitchRow::Switches switches;
	for (auto *one : getShown())
	{
		one->setBounds({});
		if (auto *turned = dynamic_cast<ParamSwitch *>(one))
			switches.push_back(turned);
		else
			knobs.push_back(one);
	}
	if (knobs.empty())
		return;
	// The knobs side by side, the switches on a line under them when there is room.
	int line = SwitchRow::height(switches, area.getWidth());
	if (area.getHeight() - line < ParamKnob::MIN_HEIGHT)
	{
		switches.clear();
		line = 0;
	}
	const int count = static_cast<int>(knobs.size()), most = juce::jlimit(1, count, area.getWidth() / CELL);
	const int rows = juce::jlimit(1, (count + most - 1) / most, (area.getHeight() - line) / ParamKnob::MIN_HEIGHT), across = juce::jmin(most, (count + rows - 1) / rows), height = juce::jmin(TALLEST, (area.getHeight() - line) / rows);
	const int between = juce::jmin(GAP, area.getHeight() - rows * height - line);
	area = area.withSizeKeepingCentre(area.getWidth(), rows * height + between + line);
	for (int i = 0; i < juce::jmin(count, rows * across); ++i)
		knobs[static_cast<std::size_t>(i)]->setBounds(area.getX() + i % across * CELL, area.getY() + i / across * height, CELL, height);
	SwitchRow::lay(switches, area.removeFromBottom(line).withTrimmedLeft(GAP));
}

void StripDetail::paint(juce::Graphics &g)
{
	g.setColour(juce::Colour(ui::palette().charcoalDark));
	g.fillRoundedRectangle(getLocalBounds().toFloat(), 12.0f);
	g.setColour(ui::moduleInk(module));
	g.setFont(titleFont());
	g.drawText(instrument::MODULE_NAMES[module], getLocalBounds().reduced(PAD, 6).removeFromTop(HEAD).removeFromLeft(NAME), juce::Justification::centredLeft);
}

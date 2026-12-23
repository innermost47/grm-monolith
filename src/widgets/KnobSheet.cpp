// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "KnobSheet.h"
#include "ControlCell.h"
#include "../core/MixerConstants.hpp"
#include "../core/MouthConstants.hpp"
#include "../core/ParameterRegistry.h"
#include "../core/StringBridgeConstants.hpp"
#include "../core/VocalConstants.hpp"

namespace
{
	constexpr int PAD = 16, EDGE = 6, TITLE = 26, CELL = 82, MIN_ROW = ParamKnob::MIN_HEIGHT, MAX_ROW = 104;

	int rowsFor(int cells, int columns) { return (cells + columns - 1) / columns; }

	std::vector<std::pair<const char *, std::vector<std::string>>> layout()
	{
		std::vector<std::string> mouth;
		for (const auto &organ : instrument::mouth::ORGANS)
			mouth.push_back(organ.id);
		auto snares = instrument::ParameterRegistry::snareUnitSuffixes();
		snares.erase(std::remove(snares.begin(), snares.end(), std::string("snare_strands")), snares.end());
		return {{"Body", {"pitch", "size", "thickness", "tension", "shape", instrument::vocal::HARMONIC_ID, instrument::bridge::CURVE_ID}},
				{"Resonance", {"pos", "pickup", "loss", "tilt", "detune", "key_spread"}},
				{"Excitation", {"force", "hardness", "release"}},
				{"Lips", {"lip_call", "lip_interval", "lip_toot", "lip_nose", instrument::LIPS_SHUT_ID}},
				{"Mouth", mouth},
				{"Snares", snares},
				{"Level and place", {instrument::mixer::GAIN_ID, "pan", "distance"}}};
	}
}

KnobSheet::KnobSheet(UiContext &context, ModuleControlWatcher &watched, int m)
	: ui(context), watcher(watched), module(m), prefix(instrument::ParameterRegistry::modulePrefix(m)), strands(context, prefix + "snare_strands", ui::moduleColour(m))
{
	for (const auto &[title, suffixes] : layout())
	{
		Section section;
		section.title = title;
		section.suffixes = suffixes;
		for (const auto &suffix : suffixes)
		{
			section.controls.push_back(makeCell(ui, prefix + juce::String(suffix), ui::moduleColour(module)));
			addAndMakeVisible(*section.controls.back());
		}
		sections.push_back(std::move(section));
	}
	addChildComponent(strands);
	refresh();
}

void KnobSheet::refresh()
{
	for (auto &section : sections)
	{
		section.shown = false;
		for (std::size_t i = 0; i < section.controls.size(); ++i)
		{
			auto &control = *section.controls[i];
			const auto view = watcher.view(section.suffixes[i]);
			control.setView(view);
			control.setVisible(watcher.owns(section.suffixes[i]) && view.heard); // what is not heard on this body is not shown
			section.shown |= control.isVisible();
		}
	}
	strands.setVisible(watcher.hasSnares() && watcher.view("snare_strands").heard);
	resized();
	repaint();
}

std::vector<ParamControl *> KnobSheet::Section::knobs() const
{
	std::vector<ParamControl *> found;
	for (const auto &control : controls)
		if (control->isVisible() && dynamic_cast<ParamSwitch *>(control.get()) == nullptr)
			found.push_back(control.get());
	return found;
}

SwitchRow::Switches KnobSheet::Section::switches() const
{
	SwitchRow::Switches found;
	for (const auto &control : controls)
		if (auto *one = dynamic_cast<ParamSwitch *>(control.get()); one != nullptr && one->isVisible())
			found.push_back(one);
	return found;
}

int KnobSheet::columnsIn(int width) const { return juce::jmax(3, (width - 2 * PAD) / CELL); }

void KnobSheet::count(int columns, int width, int &rows, int &titles, int &fixed) const
{
	for (const auto &section : sections)
	{
		if (!section.shown)
			continue;
		rows += rowsFor(static_cast<int>(section.knobs().size()), columns);
		fixed += TITLE + SwitchRow::height(section.switches(), width);
		++titles;
	}
}

void KnobSheet::lay(const std::vector<juce::Component *> &cells, juce::Rectangle<int> area, int columns, int row)
{
	const int width = area.getWidth() / columns;
	for (int i = 0; i < static_cast<int>(cells.size()); ++i)
		cells[static_cast<std::size_t>(i)]->setBounds(area.getX() + i % columns * width, area.getY() + i / columns * row, width, row);
}

void KnobSheet::flow(juce::Rectangle<int> area)
{
	std::vector<juce::Component *> cells;
	SwitchRow::Switches switches;
	for (auto &section : sections)
	{
		if (!section.shown)
			continue;
		if (section.title == "Snares")
			cells.push_back(&strands);
		const auto knobs = section.knobs();
		cells.insert(cells.end(), knobs.begin(), knobs.end());
		const auto own = section.switches();
		switches.insert(switches.end(), own.begin(), own.end());
	}
	const int columns = columnsIn(getWidth()), rows = juce::jmax(1, rowsFor(static_cast<int>(cells.size()), columns));
	const int row = juce::jmin(MAX_ROW, (area.getHeight() - SwitchRow::height(switches, area.getWidth())) / rows);
	lay(cells, area, columns, row);
	strands.setBounds(strands.getBounds().withSizeKeepingCentre(area.getWidth() / columns - 4, TITLE));
	SwitchRow::lay(switches, area.withTrimmedTop(rows * row));
}

void KnobSheet::resized()
{
	auto area = getLocalBounds().reduced(PAD, EDGE);
	const int columns = columnsIn(getWidth());
	int rows = 0, titles = 0, fixed = 0;
	count(columns, area.getWidth(), rows, titles, fixed);
	titled = fixed + rows * MIN_ROW <= area.getHeight();
	const int row = juce::jlimit(MIN_ROW, MAX_ROW, rows > 0 ? (area.getHeight() - fixed) / rows : MAX_ROW);
	const int gap = titles > 0 ? juce::jlimit(0, 26, (area.getHeight() - fixed - rows * row) / titles) : 0;
	for (auto &section : sections)
	{
		if (!section.shown)
			continue;
		if (!titled)
			break;
		area.removeFromTop(gap);
		section.top = area.getY();
		auto title = area.removeFromTop(TITLE);
		if (section.title == "Snares")
			strands.setBounds(title.withTrimmedLeft(110).withWidth(130).reduced(0, 1));
		const auto knobs = section.knobs();
		lay({knobs.begin(), knobs.end()}, area.removeFromTop(row * rowsFor(static_cast<int>(knobs.size()), columns)), columns, row);
		const auto switches = section.switches();
		SwitchRow::lay(switches, area.removeFromTop(SwitchRow::height(switches, area.getWidth())));
	}
	if (!titled)
		flow(area);
	repaint();
}

void KnobSheet::paint(juce::Graphics &g)
{
	if (!titled)
		return;
	g.setColour(ui::moduleInk(module));
	g.setFont(juce::FontOptions(17.0f, juce::Font::bold));
	for (const auto &section : sections)
		if (section.shown)
			g.drawText(section.title, PAD, section.top, getWidth() - 2 * PAD, TITLE, juce::Justification::centredLeft);
}

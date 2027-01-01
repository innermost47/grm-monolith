// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/knobs/KnobSheet.h"
#include <algorithm>
#include "widgets/knobs/ControlCell.h"
#include "core/mix/MixerConstants.hpp"
#include "core/winds/MouthConstants.hpp"
#include "core/modules/ParameterRegistry.h"
#include "core/strings/bridge/StringBridgeConstants.hpp"
#include "core/winds/VocalConstants.hpp"

namespace
{
	constexpr int PAD = 16, EDGE = 6, TITLE = 26, CELL = 82, MIN_ROW = ParamKnob::MIN_HEIGHT, MAX_ROW = 104;
	constexpr int LEAST_ROW = 44; // all of them small rather than a part of them
	constexpr const char *SNARES = "Snares";

	int rowsFor(int cells, int columns) { return (cells + columns - 1) / columns; }

	std::vector<std::pair<const char *, std::vector<std::string>>> layout()
	{
		std::vector<std::string> mouth;
		for (const auto &organ : instrument::mouth::ORGANS)
			mouth.push_back(organ.id);
		auto snares = instrument::ParameterRegistry::snareUnitSuffixes();
		snares.erase(std::remove(snares.begin(), snares.end(), std::string("snare_strands")), snares.end());
		return {{"Level and place", {instrument::mixer::GAIN_ID, "pan", "distance"}}, // the gain is always the first knob of a module
				{"Body", {"pitch", "size", "thickness", "tension", "shape", instrument::vocal::HARMONIC_ID, instrument::bridge::CURVE_ID}},
				{"Resonance", {"pos", "pickup", "loss", "tilt", "detune", "key_spread"}},
				{"Excitation", {"force", "hardness", "release"}},
				{"Lips", {"lip_call", "lip_interval", "lip_toot", "lip_nose", instrument::LIPS_SHUT_ID}},
				{"Mouth", mouth},
				{SNARES, snares}};
	}
}

KnobSheet::KnobSheet(UiContext &context, ModuleControlWatcher &watched, int m)
	: ModulePage(ui::moduleColour(m)), ui(context), watcher(watched), module(m), prefix(instrument::ParameterRegistry::modulePrefix(m)), strands(context, prefix + "snare_strands", ui::moduleColour(m))
{
	for (const auto &[title, suffixes] : layout())
	{
		Section section;
		section.title = title;
		section.suffixes = suffixes;
		section.heard.assign(suffixes.size(), true);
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
			section.heard[i] = watcher.owns(section.suffixes[i]) && control.isInSight(); // what is not heard on this body is not shown, unless it says why
			section.shown |= section.heard[i];
		}
	}
	stranded = watcher.hasSnares() && watcher.view("snare_strands").heard;
	resized();
}

std::vector<ParamControl *> KnobSheet::Section::knobs() const
{
	std::vector<ParamControl *> found;
	for (std::size_t i = 0; i < controls.size(); ++i)
		if (heard[i] && dynamic_cast<ParamSwitch *>(controls[i].get()) == nullptr)
			found.push_back(controls[i].get());
	return found;
}

SwitchRow::Switches KnobSheet::Section::switches() const
{
	SwitchRow::Switches found;
	for (std::size_t i = 0; i < controls.size(); ++i)
		if (auto *one = dynamic_cast<ParamSwitch *>(controls[i].get()); one != nullptr && heard[i])
			found.push_back(one);
	return found;
}

void KnobSheet::Section::keep(bool inSight)
{
	for (std::size_t i = 0; i < controls.size(); ++i)
		controls[i]->setVisible(inSight && heard[i]);
}

int KnobSheet::columnsIn(int width) const { return juce::jmax(3, (width - 2 * PAD) / CELL); }

KnobSheet::Shown KnobSheet::shownSections()
{
	Shown found;
	for (auto &section : sections)
	{
		section.titled = section.shown;
		section.keep(true);
		if (section.shown)
			found.push_back(&section);
	}
	return found;
}

void KnobSheet::count(const Shown &shown, int columns, int width, int &rows, int &titles, int &fixed)
{
	for (const auto *section : shown)
	{
		rows += rowsFor(static_cast<int>(section->knobs().size()), columns);
		fixed += (section->titled ? TITLE : 0) + SwitchRow::height(section->switches(), width);
		++titles;
	}
}

void KnobSheet::lay(const std::vector<juce::Component *> &cells, juce::Rectangle<int> area, int columns, int row)
{
	const int width = area.getWidth() / columns;
	for (int i = 0; i < static_cast<int>(cells.size()); ++i)
		cells[static_cast<std::size_t>(i)]->setBounds(area.getX() + i % columns * width, area.getY() + i / columns * row, width, row);
}

bool KnobSheet::flow(juce::Rectangle<int> area, int columns)
{
	std::vector<juce::Component *> cells;
	SwitchRow::Switches switches;
	for (auto *section : shownSections())
	{
		if (section->isCalled(SNARES))
			cells.push_back(&strands);
		const auto knobs = section->knobs();
		cells.insert(cells.end(), knobs.begin(), knobs.end());
		const auto own = section->switches();
		switches.insert(switches.end(), own.begin(), own.end());
	}
	const int rows = juce::jmax(1, rowsFor(static_cast<int>(cells.size()), columns));
	const int row = juce::jmin(MAX_ROW, (area.getHeight() - SwitchRow::height(switches, area.getWidth())) / rows);
	if (row < LEAST_ROW)
		return false;
	for (auto &section : sections)
		section.titled = false;
	lay(cells, area, columns, row);
	strands.setBounds(strands.getBounds().withSizeKeepingCentre(area.getWidth() / columns - 4, TITLE));
	SwitchRow::lay(switches, area.withTrimmedTop(rows * row));
	return true;
}

void KnobSheet::stack(const Shown &shown, juce::Rectangle<int> area, int columns)
{
	int rows = 0, titles = 0, fixed = 0;
	count(shown, columns, area.getWidth(), rows, titles, fixed);
	const int row = juce::jlimit(MIN_ROW, MAX_ROW, rows > 0 ? (area.getHeight() - fixed) / rows : MAX_ROW);
	const int gap = titles > 0 ? juce::jlimit(0, 26, (area.getHeight() - fixed - rows * row) / titles) : 0;
	for (auto *section : shown)
	{
		area.removeFromTop(gap);
		if (section->titled)
		{
			section->top = area.getY();
			auto title = area.removeFromTop(TITLE);
			if (section->isCalled(SNARES))
				strands.setBounds(title.withTrimmedLeft(110).withWidth(130).reduced(0, 1));
		}
		const auto knobs = section->knobs();
		lay({knobs.begin(), knobs.end()}, area.removeFromTop(row * rowsFor(static_cast<int>(knobs.size()), columns)), columns, row);
		const auto switches = section->switches();
		SwitchRow::lay(switches, area.removeFromTop(SwitchRow::height(switches, area.getWidth())));
	}
}

KnobSheet::Shown KnobSheet::partInSight(const Shown &shown, juce::Rectangle<int> &area, int columns)
{
	std::vector<PageParts::Block> blocks;
	for (auto *section : shown)
	{
		int rows = 0, titles = 0, fixed = 0;
		section->titled = section->isCalled(SNARES); // its list stands beside it
		count({section}, columns, area.getWidth(), rows, titles, fixed);
		if (std::any_of(section->controls.begin(), section->controls.end(), [](const auto &one) { return one->isMouseOverOrDragging(true); }))
			parts.hold(section->title);
		blocks.push_back({section->title, fixed + rows * MIN_ROW, section->titled ? 0 : TITLE});
	}
	const auto part = parts.offer(blocks, area);
	for (auto &section : sections)
		section.keep(false);
	Shown found;
	for (const int index : part)
	{
		auto *section = shown[static_cast<std::size_t>(index)];
		section->keep(true);
		section->titled |= part.size() > 1;
		found.push_back(section);
	}
	for (auto &section : sections)
		section.titled &= std::find(found.begin(), found.end(), &section) != found.end();
	return found;
}

void KnobSheet::resized()
{
	auto area = getLocalBounds().reduced(PAD, EDGE);
	const int columns = columnsIn(getWidth());
	auto shown = shownSections();
	strands.setVisible(stranded);
	int rows = 0, titles = 0, fixed = 0;
	count(shown, columns, area.getWidth(), rows, titles, fixed);
	const bool whole = fixed + rows * MIN_ROW <= area.getHeight();
	if (whole || flow(area, columns))
		parts.hide();
	else
	{
		shown = partInSight(shown, area, columns);
		strands.setVisible(stranded && std::any_of(shown.begin(), shown.end(), [](const auto *section) { return section->isCalled(SNARES); }));
	}
	if (whole || parts.isShown())
		stack(shown, area, columns);
	repaint();
}

void KnobSheet::paint(juce::Graphics &g)
{
	g.setColour(ui::moduleInk(module));
	g.setFont(juce::FontOptions(17.0f, juce::Font::bold));
	for (const auto &section : sections)
		if (section.shown && section.titled)
			g.drawText(section.title, PAD, section.top, getWidth() - 2 * PAD, TITLE, juce::Justification::centredLeft);
}

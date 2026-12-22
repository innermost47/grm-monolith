// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "KnobSheet.h"
#include "../core/MouthConstants.hpp"
#include "../core/ParameterRegistry.h"
#include "../core/StringBridgeConstants.hpp"
#include "../core/VocalConstants.hpp"

namespace
{
	constexpr int PAD = 16, EDGE = 10, TITLE = 26, CELL = 82, MIN_ROW = 60, MAX_ROW = 104, SWITCHES = 34;
	constexpr const char *PLAYED = "Played by";

	std::vector<std::pair<const char *, std::vector<std::string>>> layout()
	{
		std::vector<std::string> mouth;
		for (const auto &organ : instrument::mouth::ORGANS)
			mouth.push_back(organ.id);
		auto snares = instrument::ParameterRegistry::snareUnitSuffixes();
		snares.erase(std::remove(snares.begin(), snares.end(), std::string("snare_strands")), snares.end());
		return {{PLAYED, {"keytrack", "keyboard", instrument::SEQ_ROUTE_ID}},
				{"Body", {"pitch", "size", "thickness", "tension", "shape", instrument::vocal::HARMONIC_ID, instrument::bridge::CURVE_ID}},
				{"Resonance", {"pos", "pickup", "loss", "tilt", "detune", "key_spread"}},
				{"Excitation", {"force", "hardness", "release"}},
				{"Lips", {"lip_toot", "lip_nose", instrument::LIPS_SHUT_ID, "lip_call", "lip_interval"}},
				{"Mouth", mouth},
				{"Snares", snares},
				{"Place", {"pan", "distance"}}};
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
			const auto id = prefix + juce::String(suffix);
			if (dynamic_cast<juce::AudioParameterBool *>(ui.state.getParameter(id)) != nullptr)
				section.controls.push_back(std::make_unique<ParamSwitch>(ui, id, ui::moduleColour(module)));
			else
				section.controls.push_back(std::make_unique<ParamKnob>(ui, id, ui::moduleColour(module)));
			addAndMakeVisible(*section.controls.back());
		}
		sections.push_back(std::move(section));
	}
	addChildComponent(strands);
	refresh();
}

bool KnobSheet::belongs(const Section &section) const
{
	if (section.title == "Lips")
		return watcher.usesLips();
	if (section.title == "Mouth")
		return watcher.hasMouth();
	if (section.title == "Snares")
		return watcher.hasSnares();
	return true;
}

void KnobSheet::refresh()
{
	constexpr const char *ROUTES[] = {"Follows the notes", "Keyboard", "Sequencer"};
	for (auto &section : sections)
	{
		section.shown = false;
		for (std::size_t i = 0; i < section.controls.size(); ++i)
		{
			auto &control = *section.controls[i];
			const auto view = watcher.view(section.suffixes[i]);
			control.setView(view);
			const bool route = section.title == PLAYED;
			if (route)
				control.setCaption(ROUTES[i]);
			// What is not heard on this body is not shown; how it is played always is.
			control.setVisible(route || (belongs(section) && view.heard));
			section.shown |= control.isVisible();
		}
	}
	strands.setVisible(watcher.hasSnares());
	resized();
	repaint();
}

int KnobSheet::columnsIn(int width) const { return juce::jmax(3, (width - 2 * PAD) / CELL); }

void KnobSheet::count(int columns, int &rows, int &titles) const
{
	for (const auto &section : sections)
	{
		if (!section.shown || section.title == PLAYED)
			continue;
		const auto shown = std::count_if(section.controls.begin(), section.controls.end(), [](const auto &c) { return c->isVisible(); });
		rows += (static_cast<int>(shown) + columns - 1) / columns;
		++titles;
	}
}

void KnobSheet::flow(juce::Rectangle<int> area)
{
	std::vector<juce::Component *> cells;
	for (auto &section : sections)
	{
		if (section.title == PLAYED)
			continue;
		if (section.shown && section.title == "Snares")
			cells.push_back(&strands);
		for (auto &control : section.controls)
			if (control->isVisible())
				cells.push_back(control.get());
	}
	const int columns = columnsIn(getWidth()), rows = juce::jmax(1, (static_cast<int>(cells.size()) + columns - 1) / columns);
	const int height = juce::jmin(MAX_ROW, area.getHeight() / rows), width = area.getWidth() / columns;
	for (int i = 0; i < static_cast<int>(cells.size()); ++i)
	{
		const juce::Rectangle<int> cell(area.getX() + i % columns * width, area.getY() + i / columns * height, width, height);
		auto *part = cells[static_cast<std::size_t>(i)];
		part->setBounds(part == &strands ? cell.withSizeKeepingCentre(width - 4, TITLE) : cell);
	}
}

void KnobSheet::resized()
{
	auto area = getLocalBounds().reduced(PAD, EDGE);
	const int columns = columnsIn(getWidth());
	int rows = 0, titles = 0;
	count(columns, rows, titles);
	const int fixed = SWITCHES + titles * TITLE;
	titled = fixed + rows * MIN_ROW <= area.getHeight();
	const int row = juce::jlimit(MIN_ROW, MAX_ROW, rows > 0 ? (area.getHeight() - fixed) / rows : MAX_ROW);
	const int gap = titles > 0 ? juce::jlimit(0, 26, (area.getHeight() - fixed - rows * row) / titles) : 0;
	for (auto &section : sections)
	{
		if (!section.shown)
			continue;
		if (section.title == PLAYED)
		{
			auto line = area.removeFromTop(SWITCHES);
			const int width = line.getWidth() / static_cast<int>(section.controls.size());
			for (auto &control : section.controls)
				control->setBounds(line.removeFromLeft(width).reduced(0, 3));
			continue;
		}
		if (!titled)
			break;
		area.removeFromTop(gap);
		section.top = area.getY();
		auto title = area.removeFromTop(TITLE);
		if (section.title == "Snares")
			strands.setBounds(title.withTrimmedLeft(110).withWidth(130).reduced(0, 1));
		int column = 0;
		auto line = area.removeFromTop(row);
		for (auto &control : section.controls)
		{
			if (!control->isVisible())
				continue;
			if (column == columns)
			{
				column = 0;
				line = area.removeFromTop(row);
			}
			const int width = line.getWidth() / columns;
			control->setBounds(line.withX(line.getX() + column * width).withWidth(width));
			++column;
		}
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
		if (section.shown && section.title != PLAYED)
			g.drawText(section.title, PAD, section.top, getWidth() - 2 * PAD, TITLE, juce::Justification::centredLeft);
}

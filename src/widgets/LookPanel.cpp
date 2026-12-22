// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "LookPanel.h"
#include "../PluginProcessor.h"
#include "../core/ParameterRegistry.h"
#include "../models/ui.hpp"
#include "../style/CharacterSketch.h"
#include "../style/Skins.h"

namespace
{
	constexpr int ROW = 38, GAP = 12, NAMES = 26;
}

LookPanel::LookPanel(UiContext &context) : ui(context)
{
	setName("Look");
	auto &look = ui.view.look;
	const auto changed = [this] { ui.processor.updateHostDisplay(juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true)); };
	const auto choices = [](juce::ComboBox &menu, int id)
	{
		for (const auto &skin : Skins::all())
			menu.addItem(skin.name, id++);
	};
	window.setName("look_window");
	choices(window, 1);
	window.onChange = [this, &look, changed] { look.skin.store(window.getSelectedId() - 1); changed(); };
	addAndMakeVisible(window);
	same.setName("look_same");
	same.setTooltip("Every module takes the look of the window and the character of the first one");
	same.onClick = [this, &look, changed]
	{
		for (std::size_t m = 0; m < columns.size(); ++m)
		{
			look.skins[m].store(0);
			look.characters[m].store(look.characters[0].load());
		}
		changed();
	};
	addAndMakeVisible(same);
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
	{
		auto column = std::make_unique<Column>();
		const auto at = static_cast<std::size_t>(m);
		const juce::String prefix(instrument::ParameterRegistry::modulePrefix(m));
		column->picture = std::make_unique<MusicianView>(ui, m);
		column->character.setName(prefix + "look_character");
		column->character.addItemList(CharacterSketch::names(), 1);
		column->character.onChange = [&look, &menu = column->character, at, changed] { look.characters[at].store(menu.getSelectedId() - 1); changed(); };
		column->skin.setName(prefix + "look_skin");
		column->skin.addItem("As the window", 1);
		column->skin.addSeparator();
		choices(column->skin, 2);
		column->skin.onChange = [&look, &menu = column->skin, at, changed] { look.skins[at].store(menu.getSelectedId() - 1); changed(); };
		for (auto *part : std::initializer_list<juce::Component *>{column->picture.get(), &column->character, &column->skin})
			addAndMakeVisible(part);
		columns.push_back(std::move(column));
	}
	refresh();
	ui.frames.add(this);
}

LookPanel::~LookPanel() { ui.frames.remove(this); }

void LookPanel::open(UiContext &context)
{
	auto dialog = std::make_unique<Modal>("Look of this project");
	const ui::Dimensions sizes;
	dialog->setContent(std::make_unique<LookPanel>(context), WIDTH + sizes.modalSide, HEIGHT);
	dialog->addButton("Done");
	dialog->staysOverDesk = true;
	context.present(std::move(dialog));
}

void LookPanel::frame(double)
{
	if (ui.view.look.read() != shown)
		refresh();
}

void LookPanel::refresh()
{
	shown = ui.view.look.read();
	window.setSelectedId(shown.skin + 1, juce::dontSendNotification);
	for (std::size_t m = 0; m < columns.size(); ++m)
	{
		columns[m]->character.setSelectedId(shown.characters[m] + 1, juce::dontSendNotification);
		columns[m]->skin.setSelectedId(shown.skins[m] + 1, juce::dontSendNotification);
	}
	repaint();
}

void LookPanel::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	g.setColour(juce::Colour(p.mediumGrey));
	g.drawText("Window", 0, window.getY(), 70, ROW, juce::Justification::centredLeft);
	for (int m = 0; m < static_cast<int>(columns.size()); ++m)
	{
		const auto &column = *columns[static_cast<std::size_t>(m)];
		const auto place = column.picture->getBounds();
		g.setColour(ui::moduleWell(m));
		g.fillRoundedRectangle(place.withTrimmedTop(-NAMES).toFloat(), 16.0f);
		g.setColour(ui::moduleInk(m));
		g.setFont(juce::FontOptions(17.0f, juce::Font::bold));
		g.drawText(instrument::MODULE_NAMES[m], place.withY(place.getY() - NAMES + 4).withHeight(NAMES), juce::Justification::centred);
	}
}

void LookPanel::resized()
{
	auto area = getLocalBounds();
	auto top = area.removeFromTop(ROW);
	top.removeFromLeft(74);
	window.setBounds(top.removeFromLeft(260));
	same.setBounds(top.removeFromRight(200));
	area.removeFromTop(GAP + NAMES);
	const int count = static_cast<int>(columns.size()), width = (area.getWidth() - (count - 1) * GAP) / count;
	for (int m = 0; m < count; ++m)
	{
		auto column = area.withX(area.getX() + m * (width + GAP)).withWidth(width);
		auto &c = *columns[static_cast<std::size_t>(m)];
		c.skin.setBounds(column.removeFromBottom(ROW));
		column.removeFromBottom(6);
		c.character.setBounds(column.removeFromBottom(ROW));
		column.removeFromBottom(8);
		c.picture->setBounds(column);
	}
}

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/projects/LookPage.h"
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"
#include "models/window/ui.hpp"
#include "style/Skins.h"

namespace
{
	constexpr int PAD = 18, ROW = 38, GAP = 12, NAMES = 40;
}

LookPage::LookPage(UiContext &context) : ui(context)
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
	same.setTooltip("Every module takes the look of the window");
	same.onClick = [this, &look, changed]
	{
		for (auto &skin : look.skins)
			skin.store(0);
		changed();
	};
	addAndMakeVisible(same);
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
	{
		auto column = std::make_unique<Column>();
		const auto at = static_cast<std::size_t>(m);
		const juce::String prefix(instrument::ParameterRegistry::modulePrefix(m));
		column->picture = std::make_unique<ModuleDisc>(ui, m);
		column->skin.setName(prefix + "look_skin");
		column->skin.addItem("As the window", 1);
		column->skin.addSeparator();
		choices(column->skin, 2);
		column->skin.onChange = [&look, &menu = column->skin, at, changed] { look.skins[at].store(menu.getSelectedId() - 1); changed(); };
		for (auto *part : std::initializer_list<juce::Component *>{column->picture.get(), &column->skin})
			addAndMakeVisible(part);
		columns.push_back(std::move(column));
	}
	refresh();
	ui.frames.add(this);
}

LookPage::~LookPage() { ui.frames.remove(this); }

void LookPage::frame(double)
{
	if (ui.view.look.read() != shown)
		refresh();
}

void LookPage::refresh()
{
	shown = ui.view.look.read();
	window.setSelectedId(shown.skin + 1, juce::dontSendNotification);
	for (std::size_t m = 0; m < columns.size(); ++m)
		columns[m]->skin.setSelectedId(shown.skins[m] + 1, juce::dontSendNotification);
	repaint();
}

void LookPage::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	ui::drawPanelFrame(g, getLocalBounds().toFloat());
	g.setFont(juce::FontOptions(17.0f, juce::Font::bold));
	g.setColour(juce::Colour(p.gold));
	g.drawText("The look of this project", PAD, window.getY(), window.getX() - PAD, ROW, juce::Justification::centredLeft);
	for (int m = 0; m < static_cast<int>(columns.size()); ++m)
	{
		const auto &column = *columns[static_cast<std::size_t>(m)];
		ui::drawModuleFrame(g, column.bounds.toFloat(), m);
		g.setColour(ui::moduleInk(m));
		g.setFont(juce::FontOptions(17.0f, juce::Font::bold));
		g.drawText(instrument::MODULE_NAMES[m], column.bounds.withHeight(NAMES), juce::Justification::centred);
	}
}

void LookPage::resized()
{
	auto area = getLocalBounds().reduced(PAD);
	auto top = area.removeFromTop(ROW);
	top.removeFromLeft(220);
	window.setBounds(top.removeFromLeft(260));
	same.setBounds(top.removeFromRight(200));
	area.removeFromTop(GAP);
	const int count = static_cast<int>(columns.size()), width = (area.getWidth() - (count - 1) * GAP) / count;
	for (int m = 0; m < count; ++m)
	{
		auto column = area.withX(area.getX() + m * (width + GAP)).withWidth(width);
		auto &c = *columns[static_cast<std::size_t>(m)];
		c.bounds = column;
		column = column.reduced(GAP).withTrimmedTop(NAMES - GAP);
		c.skin.setBounds(column.removeFromBottom(ROW));
		column.removeFromBottom(8);
		c.picture->setBounds(column);
	}
}

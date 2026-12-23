// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "NavRail.h"
#include "../PluginProcessor.h"
#include "../models/ui.hpp"
#include "../style/IconLibrary.h"
#include "../style/Textures.h"
#include "../style/BrushStroke.h"

namespace
{
	constexpr int TITLE = 30, VIEW_HEIGHT = 58, DOCK_HEIGHT = 52, GAP = 6;
}

class NavRail::Item final : public juce::Button
{
public:
	Item(const juce::String &name, std::optional<ui::IconId> shown) : juce::Button(name), icon(shown)
	{
		setMouseCursor(juce::MouseCursor::PointingHandCursor);
	}

private:
	void paintButton(juce::Graphics &g, bool over, bool) override
	{
		const auto &p = ui::palette();
		auto area = getLocalBounds().toFloat();
		const bool on = getToggleState();
		const auto fill = icon ? juce::Colour(p.warmWhite) : juce::Colour(p.gold).withAlpha(0.22f);
		if (on || over)
		{
			g.setColour(on ? fill : juce::Colour(p.warmWhite).withAlpha(0.08f));
			g.fillRoundedRectangle(area, 17.0f);
		}
		const auto ink = juce::Colour(on && icon ? p.obsidian : p.warmWhite);
		if (icon)
			IconLibrary::getInstance().draw(g, *icon, area.removeFromTop(34.0f).withSizeKeepingCentre(20.0f, 20.0f).translated(0.0f, 3.0f), ink);
		else
		{
			g.setColour(on ? juce::Colour(p.gold) : juce::Colour(p.darkGrey));
			const auto mark = area.removeFromTop(24.0f).withSizeKeepingCentre(30.0f, 7.0f).translated(0.0f, 2.0f);
			g.fillPath(BrushStroke::line({mark.getX(), mark.getCentreY()}, {mark.getRight(), mark.getCentreY()}, mark.getHeight()));
		}
		g.setColour(ink);
		g.setFont(juce::FontOptions(ui::Typography{}.regular, juce::Font::bold));
		g.drawText(getName(), area.withTrimmedBottom(4.0f), juce::Justification::centred);
	}

	const std::optional<ui::IconId> icon;
};

NavRail::NavRail(UiContext &context) : ui(context)
{
	using instrument::MainView;
	const auto named = [](MainView view) { return juce::String(instrument::MAIN_VIEW_NAMES[static_cast<int>(view)]); };
	for (const auto &[icon, view] : {std::pair{ui::IconId::viewOverview, MainView::Overview}, {ui::IconId::viewFocus, MainView::Focus}, {ui::IconId::viewGestures, MainView::Gestures}, {ui::IconId::viewRoom, MainView::Room}})
	{
		views.push_back({view, std::make_unique<Item>(named(view), icon)});
		auto &item = *views.back().second;
		item.onClick = [this, view = view] { ui.show(view, -1); };
		addAndMakeVisible(item);
	}
	for (const auto &[name, dock] : {std::pair{"Sequencer", &ui.view.sequencer}, {"Keyboard", &ui.view.keyboard}, {"Mixer", &ui.view.mixer}})
	{
		docks.push_back(std::make_unique<Item>(name, std::nullopt));
		docks.back()->onClick = [this, dock = dock]
		{
			dock->store(!dock->load());
			refresh();
			if (onDocks)
				onDocks();
		};
		addAndMakeVisible(*docks.back());
	}
	look = std::make_unique<Item>(named(MainView::Look), ui::IconId::viewLook);
	look->setTooltip("The look of this project: its skin, and those of its modules");
	look->onClick = [this] { ui.show(MainView::Look, -1); };
	addAndMakeVisible(*look);
	home = std::make_unique<Item>("Home", ui::IconId::home);
	home->setTooltip(ui.processor.isHostDriven() ? "MIDI, folders and display" : "Projects, audio, MIDI, folders and display");
	home->onClick = [this] { ui.home(); };
	addAndMakeVisible(*home);
	refresh();
}

NavRail::~NavRail() = default;

void NavRail::refresh()
{
	for (auto &[view, item] : views)
		item->setToggleState(view == ui.view.shown(), juce::dontSendNotification);
	look->setToggleState(ui.view.shown() == instrument::MainView::Look, juce::dontSendNotification);
	const std::atomic<bool> *states[] = {&ui.view.sequencer, &ui.view.keyboard, &ui.view.mixer};
	for (std::size_t i = 0; i < docks.size(); ++i)
		docks[i]->setToggleState(states[i]->load(), juce::dontSendNotification);
}

void NavRail::paint(juce::Graphics &g)
{
	Textures::fillPanel(g, getLocalBounds().toFloat(), juce::Colour(ui::palette().charcoal), Textures::getInstance().bamboo(), 24.0f);
	g.setColour(juce::Colour(ui::palette().mediumGrey));
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	g.drawText("View", 0, 6, getWidth(), TITLE, juce::Justification::centred);
	g.drawText("Show below", 0, docks.front()->getY() - TITLE, getWidth(), TITLE, juce::Justification::centred);
}

void NavRail::resized()
{
	auto area = getLocalBounds().reduced(6, 6);
	home->setBounds(area.removeFromBottom(VIEW_HEIGHT));
	area.removeFromBottom(GAP);
	look->setBounds(area.removeFromBottom(VIEW_HEIGHT));
	area.removeFromTop(TITLE);
	for (auto &[view, item] : views)
	{
		item->setBounds(area.removeFromTop(VIEW_HEIGHT));
		area.removeFromTop(GAP);
	}
	area.removeFromTop(GAP + TITLE);
	for (auto &item : docks)
	{
		item->setBounds(area.removeFromTop(DOCK_HEIGHT));
		area.removeFromTop(GAP);
	}
}

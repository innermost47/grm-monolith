// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/shell/NavRail.h"
#include "PluginProcessor.h"
#include "models/window/ui.hpp"
#include "style/IconLibrary.h"
#include "style/BrushStroke.h"

namespace
{
	constexpr int SIDE = 44, GAP = 6, EDGE = 10, RULE = 24, MARK = 13; // px: a button, the line between the views and what opens under them
	constexpr float ICON = 20.0f, CORNER = 14.0f;
	constexpr std::size_t MIXER = 2; // of the docks
}

// An icon whose name comes beside it when the mouse is there. A view is lit, a panel that is open is golden.
class NavRail::Item final : public juce::Button
{
public:
	enum class Kind { View, Panel };
	Item(const juce::String &name, ui::IconId shown, Kind of, SideTip &shares, const bool &wanted) : juce::Button(name), icon(shown), kind(of), tip(shares), tips(wanted)
	{
		setMouseCursor(juce::MouseCursor::PointingHandCursor);
	}

private:
	juce::String said() const { return kind == Kind::View ? getName() : (getToggleState() ? "Hide the " : "Show the ") + getName().toLowerCase(); }
	void mouseEnter(const juce::MouseEvent &e) override
	{
		juce::Button::mouseEnter(e);
		if (tips)
			tip.showBeside(*this, said());
	}
	void mouseExit(const juce::MouseEvent &e) override
	{
		juce::Button::mouseExit(e);
		tip.hide();
	}
	void mouseDown(const juce::MouseEvent &e) override
	{
		tip.hide(); // it has been read, and what it says changes
		juce::Button::mouseDown(e);
	}
	void paintButton(juce::Graphics &g, bool over, bool) override
	{
		const auto &p = ui::palette();
		const bool on = getToggleState(), view = kind == Kind::View;
		if (on || over)
		{
			g.setColour(!on ? juce::Colour(p.warmWhite).withAlpha(0.08f) : view ? juce::Colour(p.warmWhite) : juce::Colour(p.gold).withAlpha(0.22f));
			g.fillRoundedRectangle(getLocalBounds().toFloat(), CORNER);
		}
		IconLibrary::getInstance().draw(g, icon, getLocalBounds().toFloat().withSizeKeepingCentre(ICON, ICON), juce::Colour(!on ? p.warmWhite : view ? p.obsidian : p.gold));
	}

	const ui::IconId icon;
	const Kind kind;
	SideTip &tip;
	const bool &tips;
};

NavRail::NavRail(UiContext &context) : ui(context), mark(context)
{
	using instrument::MainView;
	const auto named = [](MainView view) { return juce::String(instrument::MAIN_VIEW_NAMES[static_cast<int>(view)]); };
	const auto make = [this](const juce::String &name, ui::IconId icon, Item::Kind kind, std::function<void()> click)
	{
		auto item = std::make_unique<Item>(name, icon, kind, tip, ui.tips);
		item->onClick = std::move(click);
		addAndMakeVisible(*item);
		return item;
	};
	for (const auto &[icon, view] : {std::pair{ui::IconId::viewOverview, MainView::Overview}, {ui::IconId::viewFocus, MainView::Focus}, {ui::IconId::viewGestures, MainView::Gestures}, {ui::IconId::feel, MainView::Feel}, {ui::IconId::viewRoom, MainView::Room}})
		views.push_back({view, make(named(view), icon, Item::Kind::View, [this, view = view] { ui.show(view, -1); })});
	for (const auto &[name, icon, dock] : {std::tuple{"Sequencer", ui::IconId::dockSequencer, &ui.view.sequencer}, {"Keyboard", ui::IconId::roll, &ui.view.keyboard}, {"Mixer", ui::IconId::dockMixer, &ui.view.mixer}, {"Mapping", ui::IconId::mapping, &ui.view.mapping}})
		docks.push_back(make(name, icon, Item::Kind::Panel, [this, dock = dock]
		{
			dock->store(!dock->load());
			refresh();
			if (onDocks)
				onDocks();
		}));
	look = make(named(MainView::Look), ui::IconId::viewLook, Item::Kind::View, [this] { ui.show(MainView::Look, -1); });
	home = make("Home", ui::IconId::home, Item::Kind::View, [this] { ui.home(); });
	addChildComponent(mark);
	refresh();
}

NavRail::~NavRail() = default;

void NavRail::parentHierarchyChanged()
{
	if (auto *parent = getParentComponent(); parent != nullptr && tip.getParentComponent() != parent)
		parent->addChildComponent(tip);
}

void NavRail::refresh()
{
	const auto *alone = ui.processor.standalone();
	const bool hidden = alone != nullptr && alone->editing.isOpen(); // behind the editor of a take
	for (auto &[view, item] : views)
		item->setToggleState(!hidden && view == ui.view.shown(), juce::dontSendNotification);
	look->setToggleState(!hidden && ui.view.shown() == instrument::MainView::Look, juce::dontSendNotification);
	const std::atomic<bool> *states[] = {&ui.view.sequencer, &ui.view.keyboard, &ui.view.mixer, &ui.view.mapping};
	for (std::size_t i = 0; i < docks.size(); ++i)
		docks[i]->setToggleState(states[i]->load(), juce::dontSendNotification);
	mark.setVisible(!ui.view.mixer.load());
}

void NavRail::paint(juce::Graphics &g)
{
	ui::drawPanelFrame(g, getLocalBounds().toFloat());
	g.setColour(juce::Colour(ui::palette().mediumGrey).withAlpha(0.4f));
	const float y = static_cast<float>(docks.front()->getY()) - 0.5f * static_cast<float>(RULE);
	g.fillPath(BrushStroke::line({0.5f * static_cast<float>(getWidth()) - 14.0f, y}, {0.5f * static_cast<float>(getWidth()) + 14.0f, y}, 1.6f));
}

void NavRail::resized()
{
	auto area = getLocalBounds().withSizeKeepingCentre(SIDE, getHeight() - 2 * EDGE);
	home->setBounds(area.removeFromBottom(SIDE));
	area.removeFromBottom(GAP);
	look->setBounds(area.removeFromBottom(SIDE));
	for (auto &[view, item] : views)
	{
		item->setBounds(area.removeFromTop(SIDE));
		area.removeFromTop(GAP);
	}
	area.removeFromTop(RULE - GAP);
	for (auto &item : docks)
	{
		item->setBounds(area.removeFromTop(SIDE));
		area.removeFromTop(GAP);
	}
	mark.setBounds(docks[MIXER]->getBounds().removeFromBottom(MARK));
}

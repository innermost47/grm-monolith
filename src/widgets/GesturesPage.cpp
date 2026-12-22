// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "GesturesPage.h"
#include "../core/ParameterRegistry.h"
#include "../models/ui.hpp"
#include "GestureCircle.h"

namespace { constexpr int LIST = 470, GAP = 10; }

GesturesPage::GesturesPage(UiContext &context) : ui(context), circle(std::make_unique<GestureCircle>(context)), tabs(context)
{
	setName("Gestures");
	addAndMakeVisible(*circle);
	addAndMakeVisible(tabs);
	tabs.onChoose = [this](int module) { show(module); };
	show(ui.view.module.load());
}

void GesturesPage::show(int module)
{
	slots.clear();
	watcher = std::make_unique<ModuleControlWatcher>(ui.state, juce::String(instrument::ParameterRegistry::modulePrefix(module)), [this]
	{
		for (auto &slot : slots)
			slot->refresh();
	});
	for (int s = 0; s < instrument::LFOS_PER_MODULE; ++s)
	{
		slots.push_back(std::make_unique<GestureSlot>(ui, *watcher, module, s, GestureSlot::Layout::Line));
		addAndMakeVisible(*slots.back());
	}
	resized();
}

void GesturesPage::paint(juce::Graphics &g) { ui::drawPanelFrame(g, list.toFloat()); }

void GesturesPage::resized()
{
	auto area = getLocalBounds();
	list = area.removeFromRight(LIST);
	area.removeFromRight(GAP);
	circle->setBounds(area);
	auto inner = list.reduced(14, 12);
	tabs.setBounds(inner.removeFromTop(ModuleTabs::HEIGHT));
	inner.removeFromTop(8);
	const int count = static_cast<int>(slots.size());
	for (int i = 0; i < count; ++i)
		slots[static_cast<std::size_t>(i)]->setBounds(juce::Rectangle<int>::leftTopRightBottom(inner.getX(), inner.getY() + inner.getHeight() * i / count, inner.getRight(), inner.getY() + inner.getHeight() * (i + 1) / count));
}

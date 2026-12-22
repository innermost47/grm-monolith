// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "GestureTabs.h"
#include "../core/ParameterRegistry.h"

GestureTabs::GestureTabs(UiContext &context, ModuleControlWatcher &watched, int m, GestureSlot::Layout how) : ui(context), watcher(watched), module(m), layout(how)
{
	for (int s = 0; s < instrument::LFOS_PER_MODULE; ++s)
	{
		numbers.push_back(std::make_unique<juce::TextButton>(juce::String(s + 1)));
		auto &button = *numbers.back();
		button.setName(juce::String(instrument::ParameterRegistry::modulePrefix(module)) + "gesture_" + juce::String(s + 1));
		button.setTooltip("Gesture " + juce::String(s + 1));
		button.setColour(juce::TextButton::buttonOnColourId, ui::moduleColour(module));
		button.setColour(juce::TextButton::textColourOnId, juce::Colour(ui::palette().obsidian));
		button.onClick = [this, s] { ui.view.gesture[static_cast<std::size_t>(module)].store(s); show(s); };
		addAndMakeVisible(button);
	}
	show(ui.view.gesture[static_cast<std::size_t>(module)].load());
	ui.frames.add(this);
}

GestureTabs::~GestureTabs() { ui.frames.remove(this); }

void GestureTabs::show(int index)
{
	if (index == shown)
		return;
	shown = index;
	for (std::size_t i = 0; i < numbers.size(); ++i)
		numbers[i]->setToggleState(static_cast<int>(i) == index, juce::dontSendNotification);
	slot = std::make_unique<GestureSlot>(ui, watcher, module, index, layout);
	addAndMakeVisible(*slot);
	resized();
}

void GestureTabs::refresh()
{
	if (slot)
		slot->refresh();
}

void GestureTabs::frame(double)
{
	if (!isShowing())
		return;
	show(ui.view.gesture[static_cast<std::size_t>(module)].load()); // Focus and the card share the chosen one
	int now = 0;
	for (int s = 0; s < instrument::LFOS_PER_MODULE; ++s)
		now |= ui.gestures.settings(module, s).target != instrument::LfoNone ? 1 << s : 0;
	if (now == std::exchange(aimed, now))
		return;
	for (std::size_t i = 0; i < numbers.size(); ++i)
		numbers[i]->setColour(juce::TextButton::textColourOffId, (now >> i) & 1 ? ui::moduleInk(module) : juce::Colour(ui::palette().coolGrey));
}

void GestureTabs::resized()
{
	auto area = getLocalBounds();
	auto row = area.removeFromTop(layout == GestureSlot::Layout::Page ? 36 : 30);
	const int count = static_cast<int>(numbers.size());
	for (int i = 0; i < count; ++i)
		numbers[static_cast<std::size_t>(i)]->setBounds(juce::Rectangle<int>::leftTopRightBottom(row.getX() + row.getWidth() * i / count, row.getY(), row.getX() + row.getWidth() * (i + 1) / count, row.getBottom()).reduced(2, 0));
	area.removeFromTop(6);
	if (slot)
		slot->setBounds(area);
}

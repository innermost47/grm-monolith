// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "ModuleTabs.h"
#include "../core/ModuleInstrument.h"
#include "../core/ModulePower.hpp"
#include "../core/ParameterRegistry.h"
#include "../models/ui.hpp"

class ModuleTabs::Tab final : public juce::Button
{
public:
	Tab(int m, bool whole) : juce::Button(instrument::MODULE_NAMES[m]), module(m), named(whole) { setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void setInstrument(const juce::String &name)
	{
		if (name == instrument)
			return;
		instrument = name;
		if (!named)
			setTooltip(getName() + ": " + name);
		repaint();
	}

private:
	void paintButton(juce::Graphics &g, bool over, bool) override
	{
		const bool on = getToggleState();
		const auto &p = ui::palette();
		g.setColour(on ? ui::moduleColour(module) : juce::Colour(p.charcoalLight).brighter(over ? 0.1f : 0.0f));
		g.fillRoundedRectangle(getLocalBounds().toFloat(), juce::jmin(14.0f, 0.35f * getHeight()));
		g.setColour(on ? juce::Colour(p.obsidian) : ui::moduleInk(module));
		auto area = getLocalBounds().reduced(4, 4);
		g.setFont(juce::FontOptions(ui::Typography{}.subtitle, juce::Font::bold));
		if (!named)
			return g.drawText(getName().substring(0, 1), getLocalBounds(), juce::Justification::centred);
		g.drawText(getName(), area.removeFromTop(area.getHeight() / 2 + 1), juce::Justification::centred);
		g.setFont(juce::FontOptions(ui::Typography{}.regular));
		g.drawFittedText(instrument, area, juce::Justification::centred, 1, 0.7f);
	}
	const int module;
	const bool named; // else its letter
	juce::String instrument;
};

juce::String ModuleTabs::instrumentOf(juce::AudioProcessorValueTreeState &state, int module)
{
	const juce::String prefix(instrument::ParameterRegistry::modulePrefix(module));
	const auto choice = [&](const juce::String &suffix) { return juce::roundToInt(state.getRawParameterValue(prefix + suffix)->load()); };
	const int geom = instrument::power::soundingBody(static_cast<float>(choice(instrument::power::ID)), choice("geom"));
	if (geom == 0)
		return "Off";
	return instrument::ModuleInstrument::name([&](const std::string &suffix) { return state.getRawParameterValue(prefix + juce::String(suffix))->load(); });
}

ModuleTabs::ModuleTabs(UiContext &context, Size wanted) : ui(context), size(wanted)
{
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
	{
		tabs.push_back(std::make_unique<Tab>(m, size == Size::Names));
		tabs.back()->onClick = [this, m]
		{
			ui.view.module.store(m);
			frame(0.0);
		};
		addAndMakeVisible(*tabs.back());
	}
	ui.frames.add(this);
}

ModuleTabs::~ModuleTabs() { ui.frames.remove(this); }

void ModuleTabs::frame(double)
{
	if (!isShowing())
		return;
	for (int m = 0; m < static_cast<int>(tabs.size()); ++m)
		tabs[static_cast<std::size_t>(m)]->setInstrument(instrumentOf(ui.state, m));
	const int now = ui.view.module.load();
	if (std::exchange(shown, now) == now)
		return;
	for (int m = 0; m < static_cast<int>(tabs.size()); ++m)
		tabs[static_cast<std::size_t>(m)]->setToggleState(m == now, juce::dontSendNotification);
	if (onChoose)
		onChoose(now);
}

int ModuleTabs::columns() const { return size == Size::Letters ? 2 : static_cast<int>(tabs.size()); }

int ModuleTabs::rows() const { return (static_cast<int>(tabs.size()) + columns() - 1) / columns(); }

int ModuleTabs::preferredHeight() const
{
	constexpr int LETTER = 30;
	return size == Size::Names ? HEIGHT : LETTER * rows();
}

void ModuleTabs::resized()
{
	const int across = columns(), down = rows(), gap = size == Size::Names ? 3 : 2;
	for (int m = 0; m < static_cast<int>(tabs.size()); ++m)
	{
		const int column = m % across, row = m / across;
		tabs[static_cast<std::size_t>(m)]->setBounds(juce::Rectangle<int>::leftTopRightBottom(getWidth() * column / across, getHeight() * row / down, getWidth() * (column + 1) / across, getHeight() * (row + 1) / down).reduced(gap, down > 1 ? gap : 0));
	}
}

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
	explicit Tab(int m) : juce::Button(instrument::MODULE_NAMES[m]), module(m) { setMouseCursor(juce::MouseCursor::PointingHandCursor); }
	void setInstrument(const juce::String &name)
	{
		if (name == instrument)
			return;
		instrument = name;
		repaint();
	}

private:
	void paintButton(juce::Graphics &g, bool over, bool) override
	{
		const bool on = getToggleState();
		const auto &p = ui::palette();
		g.setColour(on ? ui::moduleColour(module) : juce::Colour(p.charcoalLight).brighter(over ? 0.1f : 0.0f));
		g.fillRoundedRectangle(getLocalBounds().toFloat(), 14.0f);
		g.setColour(on ? juce::Colour(p.obsidian) : ui::moduleInk(module));
		auto area = getLocalBounds().reduced(4, 4);
		g.setFont(juce::FontOptions(ui::Typography{}.subtitle, juce::Font::bold));
		g.drawText(getName(), area.removeFromTop(area.getHeight() / 2 + 1), juce::Justification::centred);
		g.setFont(juce::FontOptions(ui::Typography{}.regular));
		g.drawFittedText(instrument, area, juce::Justification::centred, 1, 0.7f);
	}
	const int module;
	juce::String instrument;
};

juce::String ModuleTabs::instrumentOf(juce::AudioProcessorValueTreeState &state, int module)
{
	const juce::String prefix(instrument::ParameterRegistry::modulePrefix(module));
	const auto choice = [&](const juce::String &suffix) { return juce::roundToInt(state.getRawParameterValue(prefix + suffix)->load()); };
	const int geom = instrument::power::soundingBody(static_cast<float>(choice(instrument::power::ID)), choice("geom"));
	if (geom == 0)
		return "Off";
	const auto suffix = instrument::ModuleInstrument::suffix(geom, choice("exciter"), choice("keytrack") != 0);
	const bool named = !suffix.empty() && (choice(juce::String(suffix)) > 0 || suffix == "voice_style");
	return state.getParameter(prefix + (named ? juce::String(suffix) : juce::String("geom")))->getCurrentValueAsText();
}

ModuleTabs::ModuleTabs(UiContext &context) : ui(context)
{
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
	{
		tabs.push_back(std::make_unique<Tab>(m));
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

void ModuleTabs::resized()
{
	const int count = static_cast<int>(tabs.size());
	for (int m = 0; m < count; ++m)
		tabs[static_cast<std::size_t>(m)]->setBounds(juce::Rectangle<int>::leftTopRightBottom(getWidth() * m / count, 0, getWidth() * (m + 1) / count, getHeight()).reduced(3, 0));
}

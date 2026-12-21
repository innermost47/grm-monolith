// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "LfoComponent.hpp"
#include "../core/LfoGenerator.h"
#include <array>
#include <map>

// Tabs only select the editor. All attachments and oscillators remain live.
class LfoBank : public juce::Component
{
public:
	LfoBank(juce::AudioProcessorValueTreeState &state, int module, const juce::String &title, juce::Colour colour,
			std::function<void(const juce::String &, juce::Component *)> menu)
		: prefix(instrument::ParameterRegistry::modulePrefix(module))
	{
		for (int slot = 0; slot < instrument::LFOS_PER_MODULE; ++slot)
		{
			const auto id = instrument::ParameterRegistry::lfoPrefix(prefix, slot);
			pages[slot] = std::make_unique<LfoComponent>(state, prefix, id, title, colour, menu);
			addChildComponent(*pages[slot]);
			preview[slot].seed(instrument::LFO_CHAOS_SEED + static_cast<unsigned>(module + slot * instrument::NUM_MODULES));
			preview[slot].reset();
		}
		for (int slot = 0; slot < instrument::LFOS_PER_MODULE; ++slot)
		{
			auto &tab = tabs[slot];
			tab.setButtonText(juce::String(slot + 1));
			tab.setTooltip("Edit " + title + " " + tab.getButtonText());
			tab.setColour(juce::TextButton::buttonOnColourId, colour);
			tab.setColour(juce::TextButton::textColourOnId, juce::Colours::black);
			tab.onClick = [this, slot] { select(slot); };
			addAndMakeVisible(tab);
		}
		for (auto &page : pages)
			page->listen([this] { refreshRouting(); });
		refreshRouting();
		select(0);
	}

	void resized() override
	{
		for (auto &page : pages)
			page->setBounds(getLocalBounds());
		const int width = juce::jlimit(1, MAX_TAB_WIDTH, (getWidth() - TITLE_WIDTH) / instrument::LFOS_PER_MODULE);
		auto strip = getLocalBounds().reduced(3, 1).removeFromTop(TAB_HEIGHT);
		strip = strip.removeFromRight(width * instrument::LFOS_PER_MODULE);
		for (auto &tab : tabs)
			tab.setBounds(strip.removeFromLeft(width).reduced(1, 0));
	}

	// A visual preview has its own clock because a polyphonic module has one phase per voice.
	void animate(double elapsed, double bpm, std::map<juce::String, double> &amounts, double barQuarters = 4.0)
	{
		beats += elapsed * bpm / 60.0;
		auto params = settings();
		for (auto &slot : params)
			slot.barQuarters = barQuarters;
		instrument::LfoRouting routing(params);
		routing.advance(params, preview, elapsed, beats, bpm);
		for (int target = instrument::LfoNone + 1; target < instrument::LfoRateBase; ++target)
			if (routing.active(target))
				amounts[juce::String(prefix + instrument::ParameterRegistry::lfoTargetSuffix(target))] = routing.amount(target);
		pages[selected]->showInputs(routing, selected);
	}

private:
	instrument::LfoRouting::Settings settings() const
	{
		instrument::LfoRouting::Settings slots;
		for (int s = 0; s < instrument::LFOS_PER_MODULE; ++s)
			slots[s] = pages[s]->settings();
		return slots;
	}

	void refreshRouting()
	{
		const instrument::LfoRouting routing(settings());
		for (int s = 0; s < instrument::LFOS_PER_MODULE; ++s)
			pages[s]->setRouting(routing, s);
	}

	static constexpr int TITLE_WIDTH = 74;
	static constexpr int TAB_HEIGHT = 16;
	static constexpr int MAX_TAB_WIDTH = 32;

	void select(int index)
	{
		selected = index;
		for (int slot = 0; slot < instrument::LFOS_PER_MODULE; ++slot)
		{
			tabs[slot].setToggleState(slot == index, juce::dontSendNotification);
			pages[slot]->setVisible(slot == index);
		}
	}

	std::string prefix;
	double beats = 0.0;
	std::array<std::unique_ptr<LfoComponent>, instrument::LFOS_PER_MODULE> pages;
	std::array<LfoTab, instrument::LFOS_PER_MODULE> tabs;
	int selected = 0;
	instrument::LfoRouting::Oscillators preview;
};

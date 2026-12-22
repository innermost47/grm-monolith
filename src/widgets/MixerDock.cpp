// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "MixerDock.h"
#include "../PluginProcessor.h"
#include "../core/ParameterRegistry.h"

MixerDock::MixerDock(UiContext &context)
{
	setName("Mixer dock");
	auto &processor = context.processor;
	const auto &p = ui::palette();
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
	{
		const juce::String prefix(instrument::ParameterRegistry::modulePrefix(m));
		auto strip = std::make_unique<Strip>();
		strip->name = instrument::MODULE_NAMES[m];
		strip->ink = ui::moduleInk(m);
		strip->level = std::make_unique<LevelBar>(context, prefix + "out_mix", ui::moduleColour(m), [&processor, m] { return std::array<float, 2>{processor.getModulePeakL(m), processor.getModulePeakR(m)}; });
		strip->pan = std::make_unique<ParamValue>(context, prefix + "pan", ui::moduleColour(m));
		strip->pan->textOf = [](double v) { const int share = juce::roundToInt(100.0 * v); return share == 0 ? juce::String("Centre") : juce::String(std::abs(share)) + (share < 0 ? " L" : " R"); };
		strip->distance = std::make_unique<ParamValue>(context, prefix + "distance", ui::moduleColour(m), juce::Justification::centredRight);
		strip->distance->textOf = [](double v) { return juce::String(v, v < 10.0 ? 2 : 1) + " m"; };
		for (auto *part : std::initializer_list<juce::Component *>{strip->level.get(), strip->pan.get(), strip->distance.get()})
			addAndMakeVisible(part);
		if (processor.isHostDriven())
		{
			strip->output = std::make_unique<juce::TextButton>("Dry");
			auto &output = *strip->output;
			output.setName(prefix + instrument::STEM_ROOM_ID);
			output.setClickingTogglesState(true);
			output.setColour(juce::TextButton::buttonOnColourId, ui::moduleColour(m));
			output.setTooltip("What this module's separate output carries when the host enables it: the module dry, or in the room");
			output.onStateChange = [&output] { output.setButtonText(output.getToggleState() ? "Room" : "Dry"); };
			strip->outputLink = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(context.state, prefix + instrument::STEM_ROOM_ID, output);
			addAndMakeVisible(output);
		}
		strips.push_back(std::move(strip));
	}
	auto master = std::make_unique<Strip>();
	master->name = "Master";
	master->ink = juce::Colour(p.gold);
	master->level = std::make_unique<LevelBar>(context, "coup_level", juce::Colour(p.gold), [&processor] { return std::array<float, 2>{processor.getMasterPeakL(), processor.getMasterPeakR()}; });
	master->gain = std::make_unique<ParamValue>(context, "coup_level", juce::Colour(p.gold), juce::Justification::centred);
	master->gain->textOf = [](double db) { return juce::String(db, 1) + " dB"; };
	addAndMakeVisible(*master->level);
	addAndMakeVisible(*master->gain);
	strips.push_back(std::move(master));
	roomMode = std::make_unique<RoomModeWatcher>(context.state, [this](bool, bool keyed)
	{
		for (auto &strip : strips)
			if (strip->distance)
				strip->distance->setEnabled(!keyed); // the keys move it then
	});
}

void MixerDock::paint(juce::Graphics &g)
{
	ui::drawPanelFrame(g, getLocalBounds().toFloat());
	for (const auto &strip : strips)
	{
		g.setColour(juce::Colour(ui::palette().charcoalLight).withAlpha(0.7f));
		g.fillRoundedRectangle(strip->bounds.toFloat(), 14.0f);
		g.setColour(strip->ink);
		g.setFont(juce::FontOptions(ui::Typography{}.subtitle, juce::Font::bold));
		g.drawText(strip->name, strip->bounds.withHeight(32).reduced(12, 0), strip->output ? juce::Justification::centredLeft : juce::Justification::centred);
	}
}

void MixerDock::resized()
{
	auto area = getLocalBounds().reduced(8);
	const int count = static_cast<int>(strips.size());
	for (int i = 0; i < count; ++i)
	{
		auto &strip = *strips[static_cast<std::size_t>(i)];
		strip.bounds = juce::Rectangle<int>::leftTopRightBottom(area.getX() + area.getWidth() * i / count, area.getY(), area.getX() + area.getWidth() * (i + 1) / count, area.getBottom()).reduced(3, 0);
		auto inner = strip.bounds.reduced(12, 0);
		auto head = inner.removeFromTop(32);
		if (strip.output)
			strip.output->setBounds(head.removeFromRight(58).reduced(0, 4));
		strip.level->setBounds(inner.removeFromTop(26));
		inner = inner.withTrimmedBottom(6);
		if (strip.gain)
			strip.gain->setBounds(inner.withSizeKeepingCentre(inner.getWidth(), 22));
		if (strip.pan)
			strip.pan->setBounds(inner.removeFromLeft(inner.getWidth() / 2).withSizeKeepingCentre(inner.getWidth(), 22));
		if (strip.distance)
			strip.distance->setBounds(inner.withSizeKeepingCentre(inner.getWidth(), 22));
	}
}

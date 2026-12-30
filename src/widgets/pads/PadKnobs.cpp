// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/pads/PadKnobs.h"
#include "PluginProcessor.h"
#include "core/modules/InstrumentBuilder.h"
#include "core/modules/ParameterRegistry.h"

namespace
{
	constexpr int GAP = 8, KNOBS = 4;

	// How far a setting is from the stroke as it was built, one way or the other.
	juce::String away(double value, const char *less, const char *more)
	{
		return std::abs(value) < 0.005 ? juce::String("As built") : juce::String(juce::roundToInt(100.0 * std::abs(value))) + " % " + (value < 0.0 ? less : more);
	}
}

PadKnobs::PadKnobs(UiContext &context, int m) : ui(context), module(m) { setName("Pad knobs"); }

juce::String PadKnobs::idOf(const char *what) const { return instrument::ParameterRegistry::modulePrefix(module) + instrument::ParameterRegistry::padId(pad, what); }

void PadKnobs::rebuild()
{
	ui.processor.edits().changeSound([this]
	{
		instrument::InstrumentBuilder::pad(instrument::KnobWriter(ui.state, instrument::ParameterRegistry::modulePrefix(module), &ui.processor.knobRests()), pad, {});
	});
}

std::unique_ptr<ParamKnob> PadKnobs::knob(const char *what, const char *caption, const char *tip, std::function<juce::String(double)> text)
{
	auto made = std::make_unique<ParamKnob>(ui, idOf(what), ui::moduleColour(module));
	made->setCaption(caption);
	if (text)
		made->setText(std::move(text));
	made->getSlider().setTooltip(tip);
	addAndMakeVisible(*made);
	return made;
}

void PadKnobs::show(int which)
{
	if (std::exchange(pad, which) == which)
		return;
	place = knob(instrument::PAD_PLACE_ID, "Place", "Towards the centre of the head or towards its rim, from where the stroke lands", [](double value) { return away(value, "in", "out"); });
	force = knob(instrument::PAD_FORCE_ID, "Force", "How strong this stroke is, against the others: struck harder, a head sounds louder and otherwise");
	hardness = knob(instrument::PAD_HARDNESS_ID, "Hardness", "How firm the hand is on this pad, or how hard the mallet", [](double value) { return away(value, "soft", "hard"); });
	gain = knob(instrument::PAD_GAIN_ID, "Mix Gain", "For the mix: the very same stroke, louder or quieter. What already rings on the head keeps its level.");
	resized();
}

void PadKnobs::paint(juce::Graphics &g)
{
	g.setColour(juce::Colour(ui::palette().steelGrey).withAlpha(0.45f));
	g.fillRect(mix);
}

void PadKnobs::resized()
{
	if (place == nullptr)
		return;
	auto area = getLocalBounds();
	const int width = (area.getWidth() - GAP) / KNOBS;
	for (auto *one : {place.get(), force.get(), hardness.get()})
		one->setBounds(area.removeFromLeft(width));
	mix = area.removeFromLeft(GAP).withSizeKeepingCentre(1, area.getHeight() - 4 * GAP);
	gain->setBounds(area);
}

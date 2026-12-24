// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PadSettings.h"
#include "Deletion.h"
#include "../PluginProcessor.h"
#include "../core/Drums.h"
#include "../core/InstrumentBuilder.h"
#include "../core/ParameterRegistry.h"
#include "../core/Tuning.h"

namespace
{
	constexpr int TITLE = 58, PILL = 34, GAP = 8, HEAR = 52, BUILT = 74, KNOBS = 4;

	// How far a setting is from the stroke as it was built, one way or the other.
	juce::String away(double value, const char *less, const char *more)
	{
		return std::abs(value) < 0.005 ? juce::String("As built") : juce::String(juce::roundToInt(100.0 * std::abs(value))) + " % " + (value < 0.0 ? less : more);
	}
}

PadSettings::PadSettings(UiContext &context, int m) : ui(context), module(m), kit(context, m)
{
	setName("Pad settings");
	const auto writer = [this] { return instrument::KnobWriter(ui.state, instrument::ParameterRegistry::modulePrefix(module), &ui.processor.knobRests()); };
	built.setTooltip("This pad plays the stroke the drum was built with");
	built.onClick = [this, writer] { ui.processor.edits().changeSound([&] { instrument::InstrumentBuilder::pad(writer(), pad, {}); }); };
	all.setTooltip("Every pad plays the stroke the drum was built with");
	const auto rebuild = [this, writer] { ui.processor.edits().changeSound([&] { instrument::InstrumentBuilder::pads(writer()); }); };
	all.onClick = [this, rebuild] { Deletion::ask(ui, *this, "Every pad as built", juce::String("Forget what was set on the sixteen pads?") + Deletion::UNDO, rebuild, "Forget"); };
	heard.setTooltip("A pad sounds when it is clicked, and again when one of its settings changes. Off, it is set in silence.");
	heard.setClickingTogglesState(true);
	heard.setToggleState(ui.view.padsHeard.load(), juce::dontSendNotification);
	heard.onClick = [this] { ui.view.padsHeard.store(heard.getToggleState()); };
	addAndMakeVisible(heard);
	addAndMakeVisible(built);
	addAndMakeVisible(all);
}

juce::String PadSettings::nameOf(int choice) const
{
	using instrument::DrumPad;
	if (choice == DrumPad::SILENT)
		return "Silent";
	const auto &stroke = instrument::Drums::strokeAt(kit.drum(), choice == DrumPad::AS_BUILT ? pad : choice - 1);
	const juce::String name = stroke.plays() ? stroke.name : "Silent";
	return choice == DrumPad::AS_BUILT ? "As built: " + name : name;
}

juce::String PadSettings::idOf(const char *what) const { return instrument::ParameterRegistry::modulePrefix(module) + instrument::ParameterRegistry::padId(pad, what); }

std::unique_ptr<ParamKnob> PadSettings::knob(const char *what, const char *caption, const char *tip, std::function<juce::String(double)> text)
{
	auto made = std::make_unique<ParamKnob>(ui, idOf(what), ui::moduleColour(module));
	made->setCaption(caption);
	if (text)
		made->setText(std::move(text));
	made->getSlider().setTooltip(tip);
	addAndMakeVisible(*made);
	return made;
}

void PadSettings::show(int which)
{
	if (std::exchange(pad, which) == which)
		return;
	stroke = std::make_unique<ParamMenu>(ui, idOf(instrument::PAD_STROKE_ID), ui::moduleColour(module));
	stroke->nameOf = [this](int choice) { return nameOf(choice); };
	stroke->isHeard = [this](int choice)
	{
		return choice == instrument::DrumPad::AS_BUILT || choice == instrument::DrumPad::SILENT || instrument::Drums::strokeAt(kit.drum(), choice - 1).plays();
	};
	stroke->refresh();
	place = knob(instrument::PAD_PLACE_ID, "Place", "Towards the centre of the head or towards its rim, from where the stroke lands", [](double value) { return away(value, "in", "out"); });
	force = knob(instrument::PAD_FORCE_ID, "Force", "How strong this stroke is, against the others: struck harder, a head sounds louder and otherwise");
	hardness = knob(instrument::PAD_HARDNESS_ID, "Hardness", "How firm the hand is on this pad, or how hard the mallet", [](double value) { return away(value, "soft", "hard"); });
	gain = knob(instrument::PAD_GAIN_ID, "Mix Gain", "For the mix: the very same stroke, louder or quieter. What already rings on the head keeps its level.");
	addAndMakeVisible(*stroke);
	resized();
	repaint();
}

void PadSettings::paint(juce::Graphics &g)
{
	g.setColour(juce::Colour(ui::palette().warmWhite));
	g.setFont(juce::FontOptions(ui::Typography{}.subtitle, juce::Font::bold));
	g.drawText("Pad " + juce::String(instrument::Tuning::noteName(DrumKit::keyOf(pad))), title, juce::Justification::centredLeft);
	g.setColour(juce::Colour(ui::palette().steelGrey).withAlpha(0.45f));
	g.fillRect(mix);
}

void PadSettings::resized()
{
	if (stroke == nullptr)
		return;
	auto area = getLocalBounds();
	auto head = area.removeFromTop(PILL);
	title = head.removeFromLeft(TITLE);
	stroke->setBounds(head);
	auto foot = area.removeFromBottom(PILL);
	heard.setBounds(foot.removeFromLeft(HEAR));
	foot.removeFromLeft(GAP);
	built.setBounds(foot.removeFromLeft(BUILT));
	all.setBounds(foot.withTrimmedLeft(GAP));
	area = area.reduced(0, GAP / 2);
	const int width = (area.getWidth() - GAP) / KNOBS;
	for (auto *one : {place.get(), force.get(), hardness.get()})
		one->setBounds(area.removeFromLeft(width));
	mix = area.removeFromLeft(GAP).withSizeKeepingCentre(1, area.getHeight() - 4 * GAP);
	gain->setBounds(area);
}

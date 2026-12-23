// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PadSettings.h"
#include "Deletion.h"
#include "../PluginProcessor.h"
#include "../core/Drums.h"
#include "../core/InstrumentBuilder.h"
#include "../core/ParameterRegistry.h"
#include "../core/Tuning.h"

namespace { constexpr int TITLE = 58, PILL = 34, GAP = 8, HEAR = 60; }

PadSettings::PadSettings(UiContext &context, int m) : ui(context), module(m), kit(context, m)
{
	setName("Pad settings");
	const auto writer = [this] { return instrument::KnobWriter(ui.state, instrument::ParameterRegistry::modulePrefix(module), &ui.processor.knobRests()); };
	built.setTooltip("This pad plays the stroke the drum was built with");
	built.onClick = [this, writer] { ui.processor.edits().changeSound([&] { instrument::InstrumentBuilder::pad(writer(), pad, {}); }); };
	all.setTooltip("Every pad plays the stroke the drum was built with");
	const auto rebuild = [this, writer] { ui.processor.edits().changeSound([&] { instrument::InstrumentBuilder::pads(writer()); }); };
	all.onClick = [this, rebuild] { Deletion::ask(ui, *this, "Every pad as built", juce::String("Forget what was set on the sixteen pads?") + Deletion::UNDO, rebuild, "Forget"); };
	heard.setTooltip("A pad sounds when it is clicked, and again when its stroke, its place or its force changes. Off, it is set in silence.");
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

void PadSettings::show(int which)
{
	if (std::exchange(pad, which) == which)
		return;
	const juce::String prefix(instrument::ParameterRegistry::modulePrefix(module));
	const auto id = [&](const char *what) { return prefix + instrument::ParameterRegistry::padId(pad, what); };
	const auto colour = ui::moduleColour(module);
	stroke = std::make_unique<ParamMenu>(ui, id(instrument::PAD_STROKE_ID), colour);
	stroke->nameOf = [this](int choice) { return nameOf(choice); };
	stroke->isHeard = [this](int choice)
	{
		return choice == instrument::DrumPad::AS_BUILT || choice == instrument::DrumPad::SILENT || instrument::Drums::strokeAt(kit.drum(), choice - 1).plays();
	};
	stroke->refresh();
	place = std::make_unique<ParamKnob>(ui, id(instrument::PAD_PLACE_ID), colour);
	place->setCaption("Place");
	place->setText([](double value) { return std::abs(value) < 0.005 ? juce::String("As built") : juce::String(juce::roundToInt(100.0 * std::abs(value))) + (value < 0.0 ? " % in" : " % out"); });
	place->getSlider().setTooltip("Towards the centre of the head or towards its rim, from where the stroke lands");
	force = std::make_unique<ParamKnob>(ui, id(instrument::PAD_FORCE_ID), colour);
	force->setCaption("Force");
	force->getSlider().setTooltip("Of this stroke, against the others");
	for (auto *part : std::initializer_list<juce::Component *>{stroke.get(), place.get(), force.get()})
		addAndMakeVisible(part);
	resized();
	repaint();
}

void PadSettings::paint(juce::Graphics &g)
{
	g.setColour(juce::Colour(ui::palette().warmWhite));
	g.setFont(juce::FontOptions(ui::Typography{}.subtitle, juce::Font::bold));
	g.drawText("Pad " + juce::String(instrument::Tuning::noteName(DrumKit::keyOf(pad))), title, juce::Justification::centredLeft);
}

void PadSettings::resized()
{
	if (stroke == nullptr)
		return;
	auto area = getLocalBounds();
	auto head = area.removeFromTop(PILL);
	title = head.removeFromLeft(TITLE);
	heard.setBounds(head.removeFromRight(HEAR));
	head.removeFromRight(GAP);
	stroke->setBounds(head);
	auto foot = area.removeFromBottom(PILL);
	built.setBounds(foot.removeFromLeft((foot.getWidth() - GAP) / 2));
	all.setBounds(foot.withTrimmedLeft(GAP));
	area = area.reduced(0, GAP / 2);
	place->setBounds(area.removeFromLeft(area.getWidth() / 2));
	force->setBounds(area);
}

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/pads/PadSettings.h"
#include "widgets/shell/Deletion.h"
#include "PluginProcessor.h"
#include "core/drums/Drums.h"
#include "core/modules/InstrumentBuilder.h"
#include "core/modules/ParameterRegistry.h"
#include "core/tuning/Tuning.h"

namespace { constexpr int TITLE = 58, PILL = 34, GAP = 8, HEAR = 52, BUILT = 74; }

PadSettings::PadSettings(UiContext &context, int m) : ui(context), module(m), kit(context.processor, m), knobs(context, m)
{
	setName("Pad settings");
	const auto writer = [this] { return instrument::KnobWriter(ui.state, instrument::ParameterRegistry::modulePrefix(module), &ui.processor.knobRests()); };
	built.setTooltip("This pad plays the stroke the drum was built with");
	built.onClick = [this] { knobs.rebuild(); };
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
	addAndMakeVisible(knobs);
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
	knobs.show(pad);
	stroke = std::make_unique<ParamMenu>(ui, knobs.idOf(instrument::PAD_STROKE_ID), ui::moduleColour(module));
	stroke->nameOf = [this](int choice) { return nameOf(choice); };
	stroke->isHeard = [this](int choice)
	{
		return choice == instrument::DrumPad::AS_BUILT || choice == instrument::DrumPad::SILENT || instrument::Drums::strokeAt(kit.drum(), choice - 1).plays();
	};
	stroke->refresh();
	addAndMakeVisible(*stroke);
	resized();
	repaint();
}

void PadSettings::paint(juce::Graphics &g)
{
	g.setColour(juce::Colour(ui::palette().warmWhite));
	g.setFont(juce::FontOptions(ui::Typography{}.subtitle, juce::Font::bold));
	g.drawText("Pad " + juce::String(instrument::Tuning::noteName(instrument::DrumKit::keyOf(pad))), title, juce::Justification::centredLeft);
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
	knobs.setBounds(area.withSizeKeepingCentre(area.getWidth(), PadKnobs::HEIGHT));
}

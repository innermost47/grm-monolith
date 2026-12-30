// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/bodies/DrumKeys.h"
#include "PluginProcessor.h"
#include "core/modules/InstrumentBuilder.h"
#include "core/modules/ParameterRegistry.h"

DrumKeys::DrumKeys(UiContext &context, ModuleControlWatcher &watched, int m) : ui(context), watcher(watched), module(m)
{
	setName(juce::String(instrument::ParameterRegistry::modulePrefix(m)) + "drum_keys");
	choice.setLit(ui::moduleColour(m), juce::Colour(ui::palette().obsidian));
	choice.button(Notes).setTooltip("The keys play notes: the head is tuned to each of them");
	choice.button(Pads).setTooltip("The keys and the pads of a controller strike the head from its centre to its rim, sixteen from C1");
	choice.onChoose = [this](int meaning) { choose(meaning); };
	addAndMakeVisible(choice);
	refresh();
}

void DrumKeys::refresh() { choice.choose(watcher.drum() != instrument::DrumFree && !watcher.followsNotes() ? Pads : Notes, false); }

void DrumKeys::choose(int meaning)
{
	const instrument::KnobWriter knobs(ui.state, instrument::ParameterRegistry::modulePrefix(module), &ui.processor.knobRests());
	ui.processor.edits().changeSound([&] { instrument::InstrumentBuilder::strike(knobs, meaning == Pads); }, 1u << module);
	refresh();
}

void DrumKeys::resized() { choice.setBounds(getLocalBounds()); }

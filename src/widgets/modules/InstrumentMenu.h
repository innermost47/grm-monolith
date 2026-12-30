// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "PluginProcessor.h"
#include "core/modules/InstrumentBuilder.h"
#include "core/modules/ModuleInstrument.h"
#include "core/modules/ParameterRegistry.h"
#include "widgets/knobs/ParamMenu.h"

// The instrument a module is: picking one builds it, in one step of the history however many knobs it turns.
class InstrumentMenu final : public ParamMenu
{
public:
	InstrumentMenu(UiContext &context, int module, const std::string &suffix)
		: ParamMenu(context, juce::String(instrument::ParameterRegistry::modulePrefix(module)) + juce::String(suffix), ui::moduleColour(module))
	{
		write = [&context, knobs = instrument::KnobWriter(context.state, instrument::ParameterRegistry::modulePrefix(module), &context.processor.knobRests()), suffix](int choice)
		{ context.processor.edits().changeSound([&] { instrument::InstrumentBuilder::choose(knobs, suffix, choice); }); };
		lineOf = [&state = context.state, prefix = instrument::ParameterRegistry::modulePrefix(module), suffix](int choice)
		{ return instrument::ModuleInstrument::line([&](const std::string &knob) { return state.getRawParameterValue(prefix + knob)->load(); }, suffix, choice); };
		refresh();
	}
};

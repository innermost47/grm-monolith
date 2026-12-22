// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "../core/InstrumentBuilder.h"
#include "../core/ParameterRegistry.h"
#include "ParamMenu.h"

// The instrument a module is: picking one builds it.
class InstrumentMenu final : public ParamMenu
{
public:
	InstrumentMenu(UiContext &context, int module, const std::string &suffix)
		: ParamMenu(context, juce::String(instrument::ParameterRegistry::modulePrefix(module)) + juce::String(suffix), ui::moduleColour(module))
	{
		write = [knobs = instrument::KnobWriter(context.state, instrument::ParameterRegistry::modulePrefix(module)), suffix](int choice)
		{ instrument::InstrumentBuilder::choose(knobs, suffix, choice); };
	}
};

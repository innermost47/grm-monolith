// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/dice/AssemblyDice.h"
#include "PluginProcessor.h"
#include "core/modules/InstrumentBuilder.h"
#include "core/modules/ParameterRegistry.h"

using namespace instrument;

AssemblyDice::AssemblyDice(UiContext &context, int module)
	: IconButton(ui::IconId::stepsDice, "Assemble a string instrument at random: strings, matter, bridge, table, body and gesture. Undo brings the last one back."), dice(std::random_device{}())
{
	const std::string prefix = ParameterRegistry::modulePrefix(module);
	setName(juce::String(prefix) + "assembly_dice");
	setColour(juce::TextButton::buttonOnColourId, ui::moduleColour(module));
	onClick = [this, &context, module, knobs = KnobWriter(context.state, prefix, &context.processor.knobRests())]
	{
		auto next = AssemblyDraw::draw(dice);
		while (next == last)
			next = AssemblyDraw::draw(dice);
		last = next;
		context.processor.edits().changeSound([&]
		{
			InstrumentBuilder::assemble(knobs, next);
			context.processor.instrumentNames().give(module, {}); // the one before had it
		}, 1u << module);
	};
}

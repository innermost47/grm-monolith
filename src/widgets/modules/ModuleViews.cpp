// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/modules/ModuleViews.h"
#include "core/modules/ParameterRegistry.h"

ModuleViews::ModuleViews(juce::AudioProcessorValueTreeState &state, const instrument::InstrumentNames &instruments) : given(instruments), shifts(state, *this)
{
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
	{
		watchers.push_back(std::make_unique<ModuleControlWatcher>(state, juce::String(instrument::ParameterRegistry::modulePrefix(m)), [this, m]
		{
			names[static_cast<std::size_t>(m)] = of(m).instrument();
			++changes;
		}));
		names.push_back(of(m).instrument());
	}
}

juce::String ModuleViews::nameOf(int module) const
{
	const auto name = given.given(module, of(module).instrumentId());
	return name.isNotEmpty() ? name : names[static_cast<std::size_t>(module)];
}

juce::String ModuleViews::saidOf(int module) const
{
	if (!of(module).bodyOff())
		return nameOf(module);
	const auto name = of(module).asleep();
	return name.isEmpty() ? juce::String("off") : name + ", off";
}

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/voice/SungKeysButton.h"
#include "PluginProcessor.h"
#include "core/modules/InstrumentBuilder.h"
#include "core/modules/ParameterRegistry.h"
#include "models/window/ui.hpp"
#include "widgets/modules/ModuleControlWatcher.h"

using instrument::KeyMeaning;

SungKeysButton::SungKeysButton(UiContext &context) : ui(context)
{
	const auto &p = ui::palette();
	fit(true);
	setName(getButtonText());
	setMouseClickGrabsKeyboardFocus(false);
	setColour(juce::TextButton::buttonOnColourId, juce::Colour(p.goldLight));
	setColour(juce::TextButton::textColourOnId, juce::Colour(p.obsidian));
	setTooltip("Each key sings the next syllable, at its own height, on the keyboard or on a controller. In the words, a click on a syllable chooses the next one.");
	onClick = [this]
	{
		const instrument::KnobWriter knobs(ui.state, instrument::ParameterRegistry::modulePrefix(track), &ui.processor.knobRests());
		const auto wanted = getToggleState() ? KeyMeaning::Notes : KeyMeaning::Words;
		ui.processor.edits().changeSound([&] { instrument::InstrumentBuilder::keys(knobs, wanted); }, 1u << track);
		follow(track);
	};
}

void SungKeysButton::follow(int module)
{
	track = module;
	setToggleState(ui.modules.of(module).keyMeaning() == KeyMeaning::Words, juce::dontSendNotification);
}

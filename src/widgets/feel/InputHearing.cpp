// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/feel/InputHearing.h"
#include "PluginProcessor.h"
#include "core/feel/AttackField.h"
#include "core/modules/ParameterRegistry.h"

using instrument::FeelInput;

InputHearing::InputHearing(UiContext &context, int its) : ui(context), strip(its)
{
	const juce::String prefix(instrument::ParameterRegistry::modulePrefix(instrument::place::FIRST_INPUT + strip));
	const auto value = [&](const char *id) { return ui.state.getRawParameterValue(prefix + id); };
	source = value(instrument::input::SOURCE);
	sensitivity = value(instrument::feel::SENSITIVITY);
	threshold = value(instrument::feel::THRESHOLD);
	curve = value(instrument::feel::CURVE);
	tone = value(instrument::feel::TONE);
}

float InputHearing::level() const { return connected() ? ui.processor.getSequencerData().feel.meter(strip) : 0.0f; }
float InputHearing::tint() const { return connected() ? ui.processor.getSequencerData().feel.colour(strip) : 0.0f; }
FeelInput InputHearing::law() const { return {FeelInput::amplitude(sensitivity->load()), FeelInput::amplitude(threshold->load()), curve->load(), tone->load()}; }

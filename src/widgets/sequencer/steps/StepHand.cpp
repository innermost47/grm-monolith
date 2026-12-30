// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/sequencer/steps/StepHand.h"
#include <cmath>
#include "core/drums/Drums.h"
#include "core/modules/ParameterRegistry.h"

namespace
{
	constexpr auto LOW = static_cast<float>(instrument::PARAM_POSITION_MIN), HIGH = static_cast<float>(instrument::PARAM_POSITION_MAX);
}

StepHand::StepHand(UiContext &context, int module)
	: drum(context.processor, module), position(context.state.getRawParameterValue(juce::String(instrument::ParameterRegistry::modulePrefix(module)) + "pos"))
{
}

float StepHand::strike(const instrument::StepState &step) const
{
	const float own = step.strikeZone.load(), zone = own > instrument::SEQ_ARTICULATION_INHERIT ? own : (position->load() - LOW) / (HIGH - LOW);
	if (!drum.plays())
		return juce::jlimit(0.0f, 1.0f, zone);
	return static_cast<float>(instrument::Drums::landing(drum.stroke(instrument::Drums::padOf(step.note.load())), LOW + zone * (HIGH - LOW)));
}

float StepHand::strike(int key) const
{
	instrument::StepState step;
	step.note.store(key);
	return strike(step);
}

void StepHand::strikeAt(instrument::StepState &step, float place) const
{
	place = juce::jlimit(0.0f, 1.0f, place);
	if (!drum.plays())
		return step.strikeZone.store(place);
	// The knob goes where it sends this stroke of the hand there.
	const auto wanted = static_cast<float>(instrument::Drums::strikePoint(drum.stroke(instrument::Drums::padOf(step.note.load())), place));
	step.strikeZone.store(juce::jlimit(-instrument::SEQ_ZONE_BEYOND, 1.0f + instrument::SEQ_ZONE_BEYOND, (wanted - LOW) / (HIGH - LOW)));
}

float StepHand::hardness(const instrument::StepState &step)
{
	const float own = step.hardness.load();
	return own >= 0.0f ? own : static_cast<float>(std::pow(step.velocity.load(), instrument::MIDI_VELOCITY_HARDNESS_CURVE));
}

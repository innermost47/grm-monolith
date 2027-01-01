// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/keys/tuning/TuningShifts.h"
#include <cmath>
#include "core/modules/ParameterRegistry.h"
#include "core/tuning/SharedTuning.h"
#include "core/tuning/TemperamentConstants.hpp"
#include "core/tuning/Tuning.h"
#include "widgets/modules/ModuleViews.h"

using namespace instrument;

TuningShifts::TuningShifts(juce::AudioProcessorValueTreeState &parameters, const ModuleViews &views) : state(parameters), modules(views)
{
	for (int m = 0; m < NUM_MODULES; ++m)
	{
		const juce::String prefix(ParameterRegistry::modulePrefix(m));
		auto one = std::make_unique<One>(state);
		one->watch.add(prefix + temperament::TONIC_ID);
		for (int d = 0; d < OCTAVE_SEMITONES; ++d)
			one->watch.add(prefix + juce::String(temperament::degreeId(d)));
		all.push_back(std::move(one));
	}
}

const TuningShifts::Cents &TuningShifts::of(int module) const
{
	auto &one = *all[static_cast<std::size_t>(module)];
	const int version = modules.version();
	if (!(one.watch.moved() | (std::exchange(one.version, version) != version)))
		return one.cents;
	const auto &what = modules.of(module);
	const bool heard = what.choosesVoicing() && what.view(temperament::degreeId(0)).heard;
	const SharedTuning scales(state);
	for (int note = 0; note < OCTAVE_SEMITONES; ++note)
		one.cents[static_cast<std::size_t>(note)] = heard ? static_cast<float>(scales.commasOf(module, note) * temperament::COMMA_CENTS) : 0.0f;
	return one.cents;
}

float TuningShifts::at(const Cents &cents, int note) { return cents[static_cast<std::size_t>(Tuning::pitchClass(note))]; }

juce::String TuningShifts::said(float cents)
{
	const int whole = juce::roundToInt(cents);
	return whole == 0 ? juce::String() : (whole > 0 ? "+" : "") + juce::String(whole) + " ct";
}

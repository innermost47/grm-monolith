// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/tuning/SharedTuning.h"
#include <cmath>
#include "core/gestures/KnobWriter.h"
#include "core/modules/ParameterRegistry.h"
#include "core/tuning/TemperamentConstants.hpp"
#include "core/tuning/Tuning.h"
#include "core/tuning/TuningLibrary.h"

namespace instrument
{
	namespace
	{
		juce::String knobOf(int module, int degree) { return juce::String(ParameterRegistry::modulePrefix(module) + temperament::degreeId(degree)); }
		// What they all say, when they do.
		template <class Value, class Read, class Same>
		std::optional<Value> agreed(Read read, Same same)
		{
			const Value first = read(0);
			for (int m = 1; m < NUM_MODULES; ++m)
				if (!same(first, read(m)))
					return std::nullopt;
			return first;
		}
	}

	int SharedTuning::tonicOf(int module) const
	{
		return juce::roundToInt(state.getRawParameterValue(juce::String(ParameterRegistry::modulePrefix(module)) + temperament::TONIC_ID)->load());
	}

	double SharedTuning::commasOf(int module, int note) const
	{
		return static_cast<double>(state.getRawParameterValue(knobOf(module, Tuning::pitchClass(note - tonicOf(module))))->load());
	}

	std::optional<double> SharedTuning::commas(int note) const
	{
		return agreed<double>([&](int m) { return commasOf(m, note); }, [](double a, double b) { return std::abs(a - b) <= TuningProfile::SAME_COMMAS; });
	}

	std::optional<int> SharedTuning::tonic() const
	{
		return agreed<int>([&](int m) { return tonicOf(m); }, [](int a, int b) { return a == b; });
	}

	bool SharedTuning::sameScale() const
	{
		return agreed<TuningProfile>([&](int m) { return TuningLibrary::capture(state, m); }, [](const TuningProfile &a, const TuningProfile &b) { return a.sameAs(b); }).has_value();
	}

	std::vector<juce::RangedAudioParameter *> SharedTuning::knobsOf(int note) const
	{
		std::vector<juce::RangedAudioParameter *> found;
		for (int m = 0; m < NUM_MODULES; ++m)
			found.push_back(state.getParameter(knobOf(m, Tuning::pitchClass(note - tonicOf(m)))));
		return found;
	}

	void SharedTuning::setNote(int note, double commas) const
	{
		for (auto *knob : knobsOf(note))
			knob->setValueNotifyingHost(knob->convertTo0to1(static_cast<float>(commas)));
	}

	void SharedTuning::setTonic(int tonic) const
	{
		for (int m = 0; m < NUM_MODULES; ++m)
			KnobWriter(state, ParameterRegistry::modulePrefix(m)).place(temperament::TONIC_ID, tonic);
	}
}

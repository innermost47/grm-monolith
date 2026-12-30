// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "core/gestures/KnobRests.h"

namespace instrument
{
	// Moves a module's knobs from a menu, each as one gesture the host can record. With `rests`, what it writes is where a
	// double-click brings them back.
	class KnobWriter
	{
	public:
		KnobWriter(juce::AudioProcessorValueTreeState &s, const juce::String &p, KnobRests *r = nullptr) : state(s), prefix(p), rests(r) {}
		void set(const juce::String &suffix, double value) const
		{
			auto *parameter = state.getParameter(prefix + suffix);
			parameter->beginChangeGesture();
			place(suffix, value);
			parameter->endChangeGesture();
		}
		double get(const juce::String &suffix) const
		{
			const auto *value = state.getRawParameterValue(prefix + suffix);
			return value != nullptr ? value->load() : 0.0;
		}
		// One of the many that a single step moves (EditHistory::changeSound).
		void place(const juce::String &suffix, double value) const
		{
			if (auto *parameter = state.getParameter(prefix + suffix))
				parameter->setValueNotifyingHost(parameter->convertTo0to1(static_cast<float>(value)));
			if (rests != nullptr)
				rests->put((prefix + suffix).toStdString(), static_cast<float>(value));
		}

	private:
		juce::AudioProcessorValueTreeState &state;
		const juce::String prefix;
		KnobRests *const rests;
	};
}

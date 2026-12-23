// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>

namespace instrument
{
	// Moves a module's knobs from a menu, each as one gesture the host can record.
	class KnobWriter
	{
	public:
		KnobWriter(juce::AudioProcessorValueTreeState &s, const juce::String &p) : state(s), prefix(p) {}
		void set(const juce::String &suffix, double value) const
		{
			auto *parameter = state.getParameter(prefix + suffix);
			parameter->beginChangeGesture();
			place(suffix, value);
			parameter->endChangeGesture();
		}
		// One of the many that a single step moves (EditHistory::changeSound).
		void place(const juce::String &suffix, double value) const
		{
			if (auto *parameter = state.getParameter(prefix + suffix))
				parameter->setValueNotifyingHost(parameter->convertTo0to1(static_cast<float>(value)));
		}

	private:
		juce::AudioProcessorValueTreeState &state;
		const juce::String prefix;
	};
}

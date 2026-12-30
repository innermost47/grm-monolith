// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include <JuceHeader.h>

// Whether any of a few parameters has moved since the last look: asked once a refresh, whichever thread moved them.
class ParamWatch final : private juce::AudioProcessorValueTreeState::Listener
{
public:
	explicit ParamWatch(juce::AudioProcessorValueTreeState &watched) : state(watched) {}
	~ParamWatch() override
	{
		for (const auto &id : ids)
			state.removeParameterListener(id, this);
	}

	void add(const juce::String &id)
	{
		ids.add(id);
		state.addParameterListener(id, this);
	}
	bool moved() { return flag.exchange(false); } // true at the first look

private:
	void parameterChanged(const juce::String &, float) override { flag.store(true); }
	juce::AudioProcessorValueTreeState &state;
	juce::StringArray ids;
	std::atomic<bool> flag{true};
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ParamWatch)
};

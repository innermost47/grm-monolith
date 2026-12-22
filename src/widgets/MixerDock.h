// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "LevelBar.h"
#include "ParamValue.h"
#include "RoomModeWatcher.h"

// The mixer under a view: one strip a source, side by side, and the master.
class MixerDock final : public juce::Component
{
public:
	explicit MixerDock(UiContext &context);

	static constexpr int HEIGHT = 112;
	juce::TextButton *outputButton(int module) const { return strips[static_cast<std::size_t>(module)]->output.get(); }

	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	struct Strip
	{
		juce::String name;
		juce::Colour ink;
		juce::Rectangle<int> bounds;
		std::unique_ptr<LevelBar> level;
		std::unique_ptr<ParamValue> pan, distance, gain;
		std::unique_ptr<juce::TextButton> output; // in a host: whether the module's own output carries the room
		std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> outputLink;
	};
	std::vector<std::unique_ptr<Strip>> strips; // the master is the last one
	std::unique_ptr<RoomModeWatcher> roomMode;
};

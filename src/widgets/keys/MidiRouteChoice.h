// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include "widgets/keys/ControllerMenu.h"
#include "widgets/knobs/ParamMenu.h"

// What plays a module: which controllers, in the Standalone, and which MIDI channel.
class MidiRouteChoice final : public juce::Component
{
public:
	MidiRouteChoice(UiContext &context, int module);
	void resized() override;

private:
	std::unique_ptr<ControllerMenu> controllers; // none in a DAW, where the tracks bring them
	ParamMenu channel;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MidiRouteChoice)
};

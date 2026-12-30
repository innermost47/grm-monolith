// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include "widgets/knobs/ParamValue.h"
#include "widgets/room/RoomKeyMenu.h"
#include "widgets/room/RoomModeWatcher.h"

// How the keys move one module: its curve, where it starts and how often it comes back. Greyed as long as the keys move nothing.
class RoomKeySettings final : public juce::Component
{
public:
	RoomKeySettings(UiContext &context, int module);
	void paint(juce::Graphics &g) override;
	void resized() override;
	static constexpr int HEIGHT = 54;

private:
	void refresh();
	RoomKeyMenu curve;
	ParamValue phase;
	ParamMenu repeats;
	bool keyed = false, turns = true;
	juce::ParameterAttachment curveLink;
	RoomModeWatcher mode;
};

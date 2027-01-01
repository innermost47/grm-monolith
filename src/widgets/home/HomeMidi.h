// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/shell/UiContext.h"
#include "widgets/home/HomeRows.h"

// The MIDI devices the standalone listens to, and the controls they have learned.
class HomeMidi final : public HomeRows
{
public:
	HomeMidi(UiContext &context, std::function<void()> showMapping);

private:
	void refresh(), refreshLater();
	void forgetAll();
	UiContext &ui;
	const std::function<void()> mapping;
	GrmMonolithAudioProcessor &processor;
	juce::MidiDeviceListConnection plugged;
};

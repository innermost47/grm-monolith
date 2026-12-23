// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "../UiContext.h"
#include "HomeRows.h"

// The MIDI devices the standalone listens to, and the controls they have learned.
class HomeMidi final : public HomeRows
{
public:
	explicit HomeMidi(UiContext &context);

private:
	void refresh(), refreshLater();
	void forgetAll();
	UiContext &ui;
	GrmMonolithAudioProcessor &processor;
	juce::MidiDeviceListConnection plugged;
};

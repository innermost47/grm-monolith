// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "HomeRows.h"

class GrmMonolithAudioProcessor;

// The MIDI devices the standalone listens to, and the controls they have learned.
class HomeMidi final : public HomeRows
{
public:
	explicit HomeMidi(GrmMonolithAudioProcessor &processor);

private:
	void refresh(), refreshLater();
	GrmMonolithAudioProcessor &processor;
	juce::MidiDeviceListConnection plugged;
};

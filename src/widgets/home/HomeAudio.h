// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/home/HomeRows.h"

// The audio device of the standalone application.
class HomeAudio final : public HomeRows, private juce::ChangeListener
{
public:
	explicit HomeAudio(juce::AudioDeviceManager &devices);
	~HomeAudio() override;

private:
	void changeListenerCallback(juce::ChangeBroadcaster *) override { refresh(); }
	void refresh();
	void change(const std::function<void(juce::AudioDeviceManager::AudioDeviceSetup &)> &edit);

	juce::AudioDeviceManager &devices;
	juce::String trouble; // what the device answered to the last change
};

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <juce_audio_processors/juce_audio_processors.h>
#include "core/engine/CoreConstants.hpp"

// Tells a panel whether the room is heard and whether it places the notes by key, now and at every change.
class RoomModeWatcher
{
public:
	using Callback = std::function<void(bool heard, bool keyed)>;

	RoomModeWatcher(juce::AudioProcessorValueTreeState &apvts, Callback callback)
		: onChange(std::move(callback)),
		  heardLink(*apvts.getParameter(instrument::ROOM_ON_ID), [this](float value) { set(heard, value); }),
		  keyedLink(*apvts.getParameter(instrument::ROOM_KEY_ID), [this](float value) { set(keyed, value); })
	{
		heardLink.sendInitialUpdate();
		keyedLink.sendInitialUpdate();
	}

private:
	void set(bool &flag, float value)
	{
		flag = value >= 0.5f;
		onChange(heard, heard && keyed);
	}

	Callback onChange;
	bool heard = true, keyed = false;
	juce::ParameterAttachment heardLink, keyedLink;
};

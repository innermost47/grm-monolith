// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include "ModuleControlWatcher.h"
#include "ParamMenu.h"
#include "ParamSwitch.h"
#include "ParamValue.h"
#include "WaveView.h"

// One gesture of a module: its movement, what it moves, its pace and its reach.
class GestureSlot final : public juce::Component, private juce::AsyncUpdater, private juce::AudioProcessorValueTreeState::Listener
{
public:
	enum class Layout
	{
		Card, // two rows, in a module's card
		Line, // one row of the Gestures view, with its number
		Page  // everything, in Focus
	};
	GestureSlot(UiContext &context, ModuleControlWatcher &watcher, int module, int slot, Layout layout);
	~GestureSlot() override;

	void refresh(); // the body changed: what each target means with it
	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	void handleAsyncUpdate() override { refresh(); }
	void parameterChanged(const juce::String &, float) override { triggerAsyncUpdate(); }

	UiContext &ui;
	ModuleControlWatcher &watcher;
	const int module, slot;
	const Layout layout;
	const juce::String prefix;
	WaveView wave;
	ParamMenu target;
	ParamValue rate, division, depth;
	std::unique_ptr<ParamSwitch> tempo, triplet;
};

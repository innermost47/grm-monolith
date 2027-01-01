// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>
#include <memory>
#include "core/gestures/GesturePreview.h"
#include "core/sequencer/SequencePreview.h"
#include "light/LightBoard.h"
#include "models/window/ViewState.hpp"
#include "widgets/keys/LetterOwners.h"
#include "widgets/mapping/MappingSpots.h"
#include "widgets/sequencer/BeatLight.h"
#include "widgets/shell/FrameClock.h"
#include "widgets/shell/Modal.h"
#include "widgets/modules/ModuleViews.h"

class GrmMonolithAudioProcessor;

// What every part of the window shares. The editor owns it and outlives them all.
struct UiContext
{
	GrmMonolithAudioProcessor &processor;
	juce::AudioProcessorValueTreeState &state;
	instrument::ViewState &view;
	instrument::GesturePreview &gestures;
	const instrument::SequencePreview &sequence; // what its curves do to the knobs
	const ModuleViews &modules; // what the knobs of each mean, what its instrument is called
	FrameClock &frames;
	const instrument::light::LightBoard &light; // up to date before the clock ticks
	// The MIDI Learn menu of a parameter, over `target`.
	std::function<void(const juce::String &parameterId, juce::Component *target)> learn;
	std::function<void(std::unique_ptr<Modal>)> present;
	// Shows `view`, on `module` when it is given.
	std::function<void(instrument::MainView view, int module)> show;
	std::function<void(const juce::String &parameterId)> touched; // a hand is on this knob
	std::function<void()> home; // opens it over the window
	std::function<void(juce::Component &target, juce::Rectangle<int> area)> markLearning; // this button waits for its pad
	bool blink = true; // of a MIDI controller to learn
	bool visiting = false; // the views go by on their own: what is docked stays as it was left
	bool tips = true; // the words that come beside what the mouse is on (Preferences)
	BeatLight beat;	   // of what waits for its bar: a scene, a track
	LetterOwners letters;
	MappingSpots spots; // what a controller can move, wherever it shows
};

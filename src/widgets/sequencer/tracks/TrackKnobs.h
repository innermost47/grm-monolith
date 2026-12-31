// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <vector>
#include "models/modules/ControlView.hpp"
#include "models/rolls/LaneLevel.hpp"
#include "models/rolls/NoteVoice.hpp"
#include "models/rolls/Phrase.hpp"
#include "widgets/shell/UiContext.h"

// The knobs a phrase can move on a track, in the words of its instrument: their names, where they stand, the menu of their
// curves.
class TrackKnobs
{
public:
	using ControlOf = std::function<instrument::ControlView(int track, int target)>;
	TrackKnobs(UiContext &context, ControlOf controls) : ui(context), controlOf(std::move(controls)) {}

	void setTrack(int newTrack) { track = newTrack; }
	instrument::ControlView control(int target) const { return controlOf(track, target); }
	float travel(int target) const; // where the knob stands
	std::vector<instrument::LaneLevel> levels(int target) const; // from the bottom
	juce::String describe(int target, float travel) const;
	juce::String valueText(int target, float travel) const; // without its name
	instrument::NoteVoice voice() const; // what the notes of the track depend on
	void fill(juce::PopupMenu &menu, const instrument::Phrase &phrase, int selected) const; // a dot marks the curves that are drawn

private:
	UiContext &ui;
	ControlOf controlOf;
	int track = 0;
};

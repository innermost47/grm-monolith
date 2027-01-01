// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <memory>
#include <vector>
#include "core/engine/CoreConstants.hpp"
#include "widgets/knobs/ParamWatch.h"

class ModuleViews;

// How far the scale of each module takes each note from equal temperament, for whoever draws keys or notes. Read again only when a scale moves.
class TuningShifts
{
public:
	using Cents = std::array<float, instrument::OCTAVE_SEMITONES>; // from C
	TuningShifts(juce::AudioProcessorValueTreeState &state, const ModuleViews &modules);
	const Cents &of(int module) const; // all at rest for a module whose keys are no notes, or that keeps its own pitch
	static float at(const Cents &cents, int note);
	static juce::String said(float cents); // "-50 ct", nothing at rest

private:
	struct One
	{
		explicit One(juce::AudioProcessorValueTreeState &state) : watch(state) {}
		ParamWatch watch;
		int version = -1; // of what the modules are
		Cents cents{};
	};
	juce::AudioProcessorValueTreeState &state;
	const ModuleViews &modules;
	std::vector<std::unique_ptr<One>> all;
};

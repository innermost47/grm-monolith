// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "../models/DrumPad.hpp"
#include "../models/DrumStroke.hpp"
#include "UiContext.h"

// A module as a drum: what each of its sixteen pads plays, read from its knobs.
class DrumKit
{
public:
	DrumKit(UiContext &context, int module);

	bool plays() const; // its keys are strokes, not notes
	int drum() const;	// DrumId, DrumFree when there is none
	instrument::DrumPads pads() const;
	instrument::DrumStroke stroke(int pad) const;
	double landing(int pad) const; // where the hand lands with the Strike Point as it stands, 0 centre .. 1 rim
	int nextPad(int pad, int way) const; // the nearest that plays, `way` 1 or -1; itself when none does
	int playing(int note) const;		 // this key, or the first one that plays when it is silent
	unsigned long long signature() const; // changes with whatever it reads
	unsigned long long signature(int pad) const; // with what is set on this pad
	unsigned long long signatureBut(int pad) const; // with all the rest

	static juce::String initials(const instrument::DrumStroke &stroke); // "Do" for Doum
	static int keyOf(int pad) { return instrument::FIRST_PAD_KEY + pad; }

private:
	using Value = const std::atomic<float> *;
	Value geom, drumId, keytrack, strikePoint, power;
	struct Knobs { Value stroke, place, force; };
	std::array<Knobs, static_cast<std::size_t>(instrument::DRUM_PADS)> knobs;
	unsigned long long sign(bool head, unsigned pads) const; // one bit each
};

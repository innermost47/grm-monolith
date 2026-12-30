// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/modules/InstrumentNames.h"
#include "models/drums/DrumPad.hpp"
#include "models/drums/DrumStroke.hpp"

class GrmMonolithAudioProcessor;

namespace instrument
{
	// A module as a drum: what each of its sixteen pads plays, read from its knobs.
	class DrumKit
	{
	public:
		DrumKit(GrmMonolithAudioProcessor &processor, int module);

		bool plays() const; // its keys are strokes, not notes
		int drum() const;	// DrumId, DrumFree when there is none; a drum that is switched off is still one
		DrumPads pads() const;
		DrumStroke stroke(int pad) const;
		double landing(int pad) const; // where the hand lands with the Strike Point as it stands, 0 centre .. 1 rim
		int padAt(double landing) const;	 // the one that lands nearest, -1 when none plays
		float zoneAt(int pad, double landing) const; // the travel of the Strike Point that takes its stroke there; pad -1: that of a note
		juce::String nameOf(int pad) const;	 // the one it was given, else that of its stroke; empty when it is silent
		juce::String labelOf(int pad) const; // the same where there is room for four letters
		juce::String strokeId(int pad) const;
		int nextPad(int pad, int way) const; // the nearest that plays, `way` 1 or -1; itself when none does
		int playing(int note) const;		 // this key, or the first one that plays when it is silent
		unsigned long long signature() const; // changes with whatever it reads
		unsigned long long signature(int pad) const; // with what is set on this pad
		unsigned long long signatureBut(int pad) const; // with all the rest

		static int keyOf(int pad) { return FIRST_PAD_KEY + pad; }

	private:
		juce::String given(int pad) const;
		const InstrumentNames &names;
		const int module;
		using Value = const std::atomic<float> *;
		Value geom, drumId, keytrack, strikePoint;
		struct Knobs { Value stroke, place, force, hardness, gain; };
		std::array<Knobs, static_cast<std::size_t>(DRUM_PADS)> knobs;
		unsigned long long sign(bool head, unsigned pads) const; // one bit each
	};
}

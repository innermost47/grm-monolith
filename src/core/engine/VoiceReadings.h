// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include "core/engine/CoreConstants.hpp"
#include "models/drums/PadStrokes.hpp"
#include "models/winds/BreathReading.hpp"
#include "models/winds/MouthReading.hpp"

namespace instrument
{

	// What the voices do, for whoever looks: the notes they hold, the pads they strike, the breath they have left. Written by the audio
	// thread at the end of each block, read from any thread.
	class VoiceReadings
	{
	public:
		void reset(); // no voice holds a note
		void holds(int module, int voice, bool playing, double note);
		void struck(int module, unsigned pads); // one bit each
		void breathes(int module, const BreathReading &now);
		void speaks(int module, const MouthGesture *mouth, const MouthOrder *order); // none: nobody sings, or not words
		void says(int module, int sound) { said[module].store(sound, std::memory_order_relaxed); } // of SpokenSounds, or -1
		void drones(int module, unsigned sounding) { held[module].store(sounding, std::memory_order_relaxed); } // one bit each

		float note(int module, int voice) const { return notes[module][voice].load(std::memory_order_relaxed) - 1.0f; } // -1: none
		PadStrokes strokes(int module) const;
		int says(int module) const { return said[module].load(std::memory_order_relaxed); }
		unsigned drones(int module) const { return held[module].load(std::memory_order_relaxed); }
		BreathReading breath(int module) const { return {air[module].load(std::memory_order_relaxed), inhales[module].load(std::memory_order_relaxed), blows[module].load(std::memory_order_relaxed), endless[module].load(std::memory_order_relaxed)}; }

		MouthReading mouth(int module) const;

	private:
		static constexpr int ORGANS = 7; // of a MouthGesture
		std::atomic<float> organs[NUM_MODULES][ORGANS]{};
		static constexpr int STROKE = 5; // numbers of a MouthStroke
		std::atomic<float> narrow[NUM_MODULES][SHUTTERS][STROKE]{};
		std::atomic<bool> speaking[NUM_MODULES]{};
		// MIDI + 1 leaves zero for an idle key.
		std::atomic<float> notes[NUM_MODULES][RENDER_VOICES]{};
		std::atomic<unsigned> pads[NUM_MODULES][DRUM_PADS]{}; // see PadStrokes
		std::atomic<float> air[NUM_MODULES]{-1.0f, -1.0f, -1.0f, -1.0f}; // see BreathReading
		std::atomic<bool> inhales[NUM_MODULES]{}, blows[NUM_MODULES]{}, endless[NUM_MODULES]{};
		std::atomic<unsigned> held[NUM_MODULES]{};
		std::atomic<int> said[NUM_MODULES]{-1, -1, -1, -1};
	};
}

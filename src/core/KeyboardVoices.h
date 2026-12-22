// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <memory>
#include "core/ModularVoice.h"

namespace instrument
{
	// A solved string belongs to (module, key). Rendering slots exist only while keys sound.
	// Slots never move: exciters and room paths keep their identity throughout a decay.
	class KeyboardVoices
	{
	public:
		void reset();
		// `replaced` flags the modules that have become another instrument (one bit each): their notes fade out.
		void update(const Model &model, double sampleRate, unsigned replaced = 0);
		// Returns a new slot, or -1 if a ringing key was restruck or the note was invalid.
		int attack(const Model &model, int note, double velocity, double sampleRate);
		void releaseKey(const Model &model, int key, bool pedal, double lift);
		void collect();
		// The wheel pulls only the notes whose key is held, and a new note starts with the wheel where it is.
		// A released note keeps the pull it had, so its release never bends.
		void applyMeend(double pull);
		ModularVoice &operator[](int slot) { return slots[slot]; }
		const int *begin() const { return sounding.data(); }
		const int *end() const { return begin() + count; }
		int size() const { return count; }

	private:
		unsigned route(const Model &model, int key, double velocity);
		void forget(int key);
		std::array<int, MIDI_KEY_COUNT> pressed{};
		std::array<double, MIDI_KEY_COUNT> velocities{};
		std::array<unsigned, MIDI_KEY_COUNT> destinations{};
		int down = 0;
		std::unique_ptr<ModularVoice[]> slots = std::make_unique<ModularVoice[]>(VOICE_POOL_SIZE);
		std::array<int, VOICE_POOL_SIZE> sounding{};
		int count = 0;
		double meendPull = 0.0;
	};
}

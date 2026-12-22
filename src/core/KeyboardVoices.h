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
		// The key that has just been lifted plays the modules that wait for it, at `velocity`, or as it was struck
		// when negative. Returns a new slot, like attack().
		int attackOnRelease(const Model &model, int key, double velocity, double sampleRate, double lift);
		// False when the key was not down.
		bool releaseKey(const Model &model, int key, bool pedal, double lift);
		void collect();
		// The wheel pulls only the notes whose key is held, and a new note starts with the wheel where it is.
		// A released note keeps the pull it had, so its release never bends.
		// -1 at the bottom of the pitch wheel, 1 at its top.
		void applyWheel(double travel);
		void applyVibrato(double depth); // 0 to 1, on the same notes
		void applyPressure(double amount); // aftertouch of the whole keyboard
		void applyKeyPressure(int key, double amount); // and of one key
		ModularVoice &operator[](int slot) { return slots[slot]; }
		const int *begin() const { return sounding.data(); }
		const int *end() const { return begin() + count; }
		int size() const { return count; }

	private:
		unsigned route(const Model &model, int key, double velocity);
		unsigned routeRelease(const Model &model, int key, double velocity);
		int open(const Model &model, int note, double velocity, double sampleRate, unsigned routed, bool lifting);
		void forget(int key);
		std::array<int, MIDI_KEY_COUNT> pressed{};
		std::array<double, MIDI_KEY_COUNT> velocities{};
		std::array<unsigned, MIDI_KEY_COUNT> destinations{};
		int down = 0;
		std::unique_ptr<ModularVoice[]> slots = std::make_unique<ModularVoice[]>(VOICE_POOL_SIZE);
		std::array<int, VOICE_POOL_SIZE> sounding{};
		int count = 0;
		double wheel = 0.0, vibrato = 0.0, pressure = 0.0;
	};
}

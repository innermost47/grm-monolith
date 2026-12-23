// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <memory>
#include "core/HeldKeys.h"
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
		static constexpr unsigned ALL_MODULES = (1u << NUM_MODULES) - 1;
		enum class Stroke
		{
			Press, // the first modules to feel a key open its voice
			Late,  // the others join it
			Lift,  // the key comes back up
			Asked, // the window asks its modules to sound, whatever keys they are given to
			Direct // the same with a hand on the body itself, whatever this key is for
		};
		// Returns a new slot, or -1 if a ringing key was restruck or the note was invalid. Only `modules` feel the key.
		int attack(const Model &model, int note, double velocity, double sampleRate, unsigned modules = ALL_MODULES, Stroke stroke = Stroke::Press);
		// The key that has just been lifted plays the modules that wait for it, at `velocity`, or as it was struck
		// when negative. Returns a new slot, like attack().
		int attackOnRelease(const Model &model, int key, double velocity, double sampleRate, const PedalLifts &lifts, unsigned modules = ALL_MODULES);
		void touchKey(int module, int key, const StepTouch &touch); // the stroke this key has just given, before it sounds
		// False when the key was not down.
		bool releaseKey(const Model &model, int key, const PedalLifts &lifts, unsigned modules = ALL_MODULES);
		void collect();
		// The wheel pulls only the notes whose key is held, and a new note starts with the wheel where it is.
		// A released note keeps the pull it had, so its release never bends.
		// -1 at the bottom of the pitch wheel, 1 at its top.
		void applyWheel(double travel, unsigned modules = ALL_MODULES);
		void applyVibrato(double depth, unsigned modules = ALL_MODULES); // 0 to 1, on the same notes
		void applyPressure(double amount, unsigned modules = ALL_MODULES); // aftertouch of the whole keyboard
		void applyKeyPressure(int key, double amount, unsigned modules = ALL_MODULES); // and of one key
		ModularVoice &operator[](int slot) { return slots[slot]; }
		const int *begin() const { return sounding.data(); }
		const int *end() const { return begin() + count; }
		int size() const { return count; }

	private:
		static bool opens(Stroke stroke) { return stroke == Stroke::Press || asks(stroke); }
		static bool asks(Stroke stroke) { return stroke == Stroke::Asked || stroke == Stroke::Direct; }
		static unsigned waitingForLift(const Model &model);
		int strike(const Model &model, int key, double velocity, double sampleRate, unsigned struck, Stroke stroke);
		unsigned route(const Model &model, int key, double velocity, unsigned struck, Stroke stroke);
		bool awaits(const Model &model, const ModularVoice &voice, int module, int key, Stroke stroke) const;
		int open(const Model &model, int note, double velocity, double sampleRate, unsigned routed, unsigned struck, unsigned asked);
		std::array<HeldKeys, NUM_MODULES> held;
		std::unique_ptr<ModularVoice[]> slots = std::make_unique<ModularVoice[]>(VOICE_POOL_SIZE);
		std::array<int, VOICE_POOL_SIZE> sounding{};
		int count = 0;
		static constexpr int EVERY_KEY = -1;
		// On the notes whose key is held, or on this one alone.
		void setHand(double HandControls::*control, double value, unsigned modules, int key);
		Hands hands{};
	};
}

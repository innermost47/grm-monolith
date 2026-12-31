// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <memory>
#include "core/midi/HeldKeys.h"
#include "core/engine/VoiceBank.h"

namespace instrument
{
	// A solved string belongs to (module, key). Rendering slots exist only while keys sound.
	// Slots never move: exciters and room paths keep their identity throughout a decay.
	class KeyboardVoices
	{
	public:
		// Whose keys they are: a hand on the keyboard, or the tracks of the sequencer, whose notes are played as they are written
		// and follow the gestures of the tracks, not the wheels.
		enum class Player
		{
			Hand,
			Track
		};
		explicit KeyboardVoices(std::shared_ptr<VoiceBank> shared = std::make_shared<VoiceBank>(), Player who = Player::Hand);
		void follow(const GestureSource *source);
		void reset();
		static int groupOf(const Model &model, int module, int key, bool written);
		// `replaced` flags the modules that have become another instrument (one bit each): their notes fade out.
		void update(const Model &model, double sampleRate, unsigned replaced = 0, unsigned turned = 0);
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
		// For the keys that are a mouth (SpeakingKeys). The voice of that module on that key goes to another one in the same breath, with
		// that strength, 0 for the one it has; from EVERY_KEY, the one that was left last, if it still sounds. False when there is none.
		static constexpr int EVERY_KEY = -1;
		bool raise(const Model &model, int module, int from, int to, double velocity);
		void say(int module, int key, const Syllable &words, double lead);
		void leaveMouth(int module, int key);
		void collect();
		// The wheel pulls only the notes whose key is held, and a new note starts with the wheel where it is.
		// A released note keeps the pull it had, so its release never bends.
		// -1 at the bottom of the pitch wheel, 1 at its top.
		void applyWheel(double travel, unsigned modules = ALL_MODULES);
		void applyVibrato(double depth, unsigned modules = ALL_MODULES); // 0 to 1, on the same notes
		void applyBreath(double blown, unsigned modules); // of a breath controller, negative without one
		void applyPressure(double amount, unsigned modules = ALL_MODULES); // aftertouch of the whole keyboard
		void applyKeyPressure(int key, double amount, unsigned modules = ALL_MODULES); // and of one key
		ModularVoice &operator[](int slot) { return slots[slot]; }
		const int *begin() const { return sounding.data(); }
		const int *end() const { return begin() + count; }
		int size() const { return count; }

	private:
		static bool opens(Stroke stroke) { return stroke == Stroke::Press || asks(stroke); }
		static bool asks(Stroke stroke) { return stroke == Stroke::Asked || stroke == Stroke::Direct; }
		unsigned waitingForLift(const Model &model) const;
		bool written() const { return player == Player::Track; }
		bool routes(const BodyModuleParams &module) const { return written() ? module.sequencerEnabled : module.keyboardEnabled; }
		bool hears(const BodyModuleParams &module, int key) const { return written() || module.hearsKey(key); }
		static int wire(const Model &model, int module, int key, bool written);
		bool canConnect(const Model &model, int module, int from, int to) const;
		int group(const Model &model, int module, int key) const { return groupOf(model, module, key, written()); }
		// One bit for each module: those the voice of a key leaves alone, and those that have none yet to sound in.
		struct Routes
		{
			unsigned elsewhere = 0, waiting = 0;
		};
		int strike(const Model &model, int key, double velocity, double sampleRate, unsigned struck, Stroke stroke);
		Routes route(const Model &model, int key, double velocity, unsigned struck, Stroke stroke);
		unsigned restrike(const Model &model, int key, double velocity, unsigned waiting, unsigned struck, unsigned asked);
		void makeRoom(int key, double sampleRate);
		void makeRoomToSpeak(const Model &model, double sampleRate); // MAX_SPEAKERS
		bool awaits(const Model &model, const ModularVoice &voice, int module, int key, Stroke stroke) const;
		int open(const Model &model, int note, double velocity, double sampleRate, unsigned routed, unsigned struck, unsigned asked);
		const std::shared_ptr<VoiceBank> bank;
		VoiceBank &slots = *bank;
		const Player player;
		const int most; // notes that nothing cuts short
		const GestureSource *gestures = nullptr;
		std::array<HeldKeys, NUM_MODULES> held;
		std::array<int, VOICE_POOL_SIZE> sounding{};
		int count = 0;
		// On the notes whose key is held, or on this one alone.
		void setHand(double HandControls::*control, double value, unsigned modules, int key);
		Hands hands{};
	};
}

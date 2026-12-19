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
		void update(const Model &model, double sampleRate);
		// Returns a new slot, or -1 if a ringing key was restruck or the note was invalid.
		int attack(const Model &model, int note, double velocity, double sampleRate);
		void collect();
		// The finger pulls only the note it stops: the latest attack follows the wheel, a new note starts with
		// the wheel where it is, and earlier notes keep the pull they had.
		void applyMeend(double pull);
		ModularVoice &operator[](int slot) { return slots[slot]; }
		const int *begin() const { return sounding.data(); }
		const int *end() const { return begin() + count; }
		int size() const { return count; }

	private:
		std::unique_ptr<ModularVoice[]> slots = std::make_unique<ModularVoice[]>(VOICE_POOL_SIZE);
		std::array<int, VOICE_POOL_SIZE> sounding{};
		int count = 0;
		int latest = -1; // the slot the wheel pulls
		double meendPull = 0.0;
	};
}

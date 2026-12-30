// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"
#include "core/engine/TripleBuffer.hpp"
#include "models/light/SoundLight.hpp"

namespace instrument
{
	// Tells the window how the bodies move, some sixty times a second. The audio thread looks at a few voices per block, so
	// that no block is ever heavier than another, and never waits for whoever reads.
	class LightMeter
	{
	public:
		static constexpr int SLOTS = RENDER_VOICES + 1; // every voice, then the wires no key plays

		void prepare(double sampleRate) { rate = sampleRate; }
		void reset();
		// A block of `samples` has gone by, where each module sent that much power (the sum of its squares).
		void advance(int samples, const double *sent);
		void struck(int module, unsigned strokes) { counted[module] += strokes; }
		// While due(), what sounds in slot() is added to picture(), then step().
		bool due() const { return owed >= 1.0; }
		int slot() const { return at; }
		SoundLight &picture() { return exchange.writeSlot(); }
		void step();

		const SoundLight *read() { return exchange.consume(); } // of the window: the latest picture, nullptr when it has it

	private:
		void publish();
		double rate = 48000.0, owed = 0.0;
		int at = 0;
		double power[NUM_MODULES]{};
		unsigned counted[NUM_MODULES]{};
		TripleBuffer<SoundLight> exchange;
	};
}

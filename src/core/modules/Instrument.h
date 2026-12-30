// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/midi/HandControls.hpp"
#include "models/sequencer/StepTouch.hpp"
#include "models/sequencer/TransportState.hpp"

namespace instrument
{
	// An instrument that is not made of GRM modules, as a place needs to know it: keys play it, and it gives the sound of each
	// instrument of its set, before any level or pan. Its own settings are its own business.
	// Everything here is asked by the audio thread, save prepare().
	class Instrument
	{
	public:
		virtual ~Instrument() = default;
		virtual void prepare(double sampleRate) = 0;
		virtual void reset() = 0; // silent at once, without allocating

		virtual void press(int piece, int note, double strength, const StepTouch &touch) = 0;
		virtual void lift(int piece, int note, double strength) = 0; // negative: as the key was struck
		// The sounding note goes to another without a new attack; false when it cannot: the other is played.
		virtual bool slide(int /*piece*/, int /*from*/, int /*to*/) { return false; }
		virtual void setPedal(double /*lift*/) {}				// 0 up to 1 down
		virtual void setHand(const HandControls & /*hand*/) {} // the wheels and the pressure under every held key
		virtual void setKeyPressure(int /*piece*/, int /*note*/, double /*amount*/) {}

		// Adds `count` samples of each piece to `out[piece]`. A range ends at every key and every step: none falls inside.
		virtual void render(const TransportState &transport, double *const *out, int count) = 0;
		// Nothing in it sounds any more: until the next key, render() is not called.
		virtual bool resting() const = 0;
	};
}

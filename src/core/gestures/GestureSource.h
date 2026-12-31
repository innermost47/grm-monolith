// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/gestures/GestureFrame.hpp"

namespace instrument
{
	// Gestures played on the sequencer's voice (curves of a phrase, later the answers of FEEL). Audio thread.
	class GestureSource
	{
	public:
		virtual ~GestureSource() = default;
		// The knobs `module` moves at this musical position; those it does not move keep the player's setting.
		virtual void gestures(int module, double ppq, GestureFrame &frame) const = 0;
		// Quarters until `module` has a rest long enough to breathe in, negative when it is not known.
		virtual double pitchOf(int, int, double) const { return 0.0; }
		virtual double waveOf(int, int, double) const { return 0.0; } // what moves it around that pitch, in semitones
		virtual double untilRest(int, double) const { return -1.0; }
		// Quarters until something sounds there again, while nothing does: whoever breathes in reads it. Negative when it is not known.
		virtual double untilNote(int) const { return -1.0; }
		virtual double breathAt(int) const { return -1.0; } // what the note that starts now is blown with, 0 to 1; negative when nothing says it
	};
}

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include "core/room/absorption/AbsorptionBank.h"
#include "core/room/DelayBuffer.h"
#include "core/room/GlidingLength.h"
#include "core/engine/GlidingValue.h"

namespace instrument
{
	// Delays that lose, at every frequency, what their length takes in the room (Jot's absorbent delay): each is read
	// at a smoothed, fractional length, through its loss for one pass. Lengths and gains glide, so the solver may
	// change them while they run.
	template <int COUNT>
	class AbsorbentDelays
	{
	public:
		// Allocates `capacity` samples (never on the audio thread); lengths are held within [minLength, capacity].
		void prepare(int i, int capacity, double minLength)
		{
			buffers[i].prepare(std::max(capacity, static_cast<int>(minLength)));
			shortest[i] = minLength;
		}
		void move(int i, double length) { lengthTarget[i] = std::clamp(length, shortest[i], buffers[i].longest()); }
		// Where a prepared delay goes: its length and its loss.
		void configure(int i, double length, const LineLoss &loss)
		{
			move(i, length);
			gainTarget[i] = loss.gain;
			losses.configure(i, loss);
		}
		// Silences the delays where they go, without allocating.
		void reset()
		{
			for (auto &buffer : buffers)
				buffer.clear();
			losses.reset();
			settle();
		}
		// Sets their glides where they go: for delays that hold nothing audible.
		void settle()
		{
			for (int i = 0; i < COUNT; ++i)
			{
				lengths[i].snap(lengthTarget[i]);
				gains[i].snap(gainTarget[i]);
			}
			losses.settle();
		}
		// The samples written a length ago, through their losses: of every delay, or of the first ones when nothing is in the
		// others. Call once per sample, before write().
		void read(double (&out)[COUNT], int used = COUNT)
		{
			for (int i = 0; i < used; ++i)
				out[i] = buffers[i].read(lengths[i].toward(lengthTarget[i]));
			losses.process(out, used);
			for (int i = 0; i < used; ++i)
				out[i] *= gains[i].toward(gainTarget[i], ROOM_LOSS_SMOOTHING);
		}
		void write(int i, double x) { buffers[i].write(x); }

	private:
		DelayBuffer buffers[COUNT];
		double shortest[COUNT] = {}, lengthTarget[COUNT] = {}, gainTarget[COUNT] = {};
		GlidingLength lengths[COUNT];
		GlidingValue gains[COUNT];
		AbsorptionBank<COUNT> losses;
	};
}

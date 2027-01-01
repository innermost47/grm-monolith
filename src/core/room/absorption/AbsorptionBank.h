// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <initializer_list>
#include "core/engine/CoreConstants.hpp"
#include "core/simd/ModalKernels.h"
#include "models/room/LineLoss.hpp"

namespace instrument
{
	// The frequency-dependent losses of several paths of the room, computed side by side: for each, a one-pole
	// low-pass (unity at DC) then a cascade of ROOM_EQ_SECTIONS biquads (direct form I, robust when its coefficients
	// change while it runs). Each section handles every path before the next one starts, so the processor works on
	// several of them at once instead of waiting for the end of one path's cascade.
	template <int PATHS>
	class AbsorptionBank
	{
	public:
		AbsorptionBank()
		{
			for (int i = 0; i < WIDTH; ++i)
				configure(i, {});
			settle();
			reset();
		}

		void reset()
		{
			for (auto &moment : signals)
				for (auto &stage : moment)
					for (double &x : stage)
						x = 0.0;
		}

		// Where a path goes: its losses slide there while it sounds, or are there at once with settle(). Between two stable biquads
		// every one on the straight way is stable too.
		void configure(int path, const LineLoss &loss)
		{
			const auto put = [&](double &to, double from)
			{
				left = to == from ? left : ROOM_LOSS_TURN;
				to = from;
			};
			put(target.numbers[path], loss.pole);
			for (int s = 0; s < ROOM_EQ_SECTIONS; ++s)
			{
				const auto &from = loss.eq[s];
				double *to = target.section(s) + path;
				for (const double one : {from.b0, from.b1, from.b2, from.a1, from.a2})
				{
					put(*to, one);
					to += WIDTH;
				}
			}
		}

		void settle()
		{
			now = target;
			left = 0;
		}

		// One sample of every path, or of the first ones when the others are silent, in place.
		void process(double (&x)[PATHS], int paths = PATHS)
		{
			if (left > 0)
				slide();
			const int width = (paths + 3) / 4 * 4;
			const int last = newest, before = (newest + 2) % 3;
			newest = (newest + 1) % 3;
			auto &coming = signals[newest];
			const auto &past1 = signals[last], &past2 = signals[before];
			for (int i = 0; i < paths; ++i)
				coming[0][i] = (1.0 - now.numbers[i]) * x[i] + now.numbers[i] * past1[0][i];
			const auto biquads = ModalKernels::get().biquads;
			for (int s = 0; s < ROOM_EQ_SECTIONS; ++s)
				biquads(width, now.section(s), WIDTH, coming[s], past1[s], past2[s], past1[s + 1], past2[s + 1], coming[s + 1]);
			for (int i = 0; i < paths; ++i)
				x[i] = coming[ROOM_EQ_SECTIONS][i];
		}

	private:
		static constexpr int WIDTH = (PATHS + 3) / 4 * 4; // whole vectors, whatever the processor's
		using Values = double[WIDTH];
		// Side by side, as the kernel reads them: the poles, then b0, b1, b2, a1 and a2 of each section.
		struct Losses
		{
			static constexpr int COUNT = (1 + 5 * ROOM_EQ_SECTIONS) * WIDTH;
			alignas(32) double numbers[COUNT] = {};
			double *section(int s) { return numbers + (1 + 5 * s) * WIDTH; }
		};

		// An equal part of the way that is left, at every sample.
		void slide()
		{
			const double share = 1.0 / left;
			if (--left == 0)
				now = target;
			else
				for (int i = 0; i < Losses::COUNT; ++i)
					now.numbers[i] += share * (target.numbers[i] - now.numbers[i]);
		}

		Losses now, target;
		int left = 0; // samples
		// What enters each section, which is also what leaves the one before it, at the last three samples.
		alignas(32) Values signals[3][ROOM_EQ_SECTIONS + 1];
		int newest = 0;
	};
}

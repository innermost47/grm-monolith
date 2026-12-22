// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/CoreConstants.hpp"
#include "models/LineLoss.hpp"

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
			reset();
		}

		void reset()
		{
			for (auto &moment : signals)
				for (auto &stage : moment)
					for (double &x : stage)
						x = 0.0;
		}

		void configure(int path, const LineLoss &loss)
		{
			pole[path] = loss.pole;
			for (int s = 0; s < ROOM_EQ_SECTIONS; ++s)
			{
				const auto &from = loss.eq[s];
				auto &to = sections[s];
				to.b0[path] = from.b0;
				to.b1[path] = from.b1;
				to.b2[path] = from.b2;
				to.a1[path] = from.a1;
				to.a2[path] = from.a2;
			}
		}

		// One sample of every path, in place.
		void process(double (&x)[PATHS])
		{
			const int last = newest, before = (newest + 2) % 3;
			newest = (newest + 1) % 3;
			auto &now = signals[newest];
			const auto &past1 = signals[last], &past2 = signals[before];
			for (int i = 0; i < PATHS; ++i)
				now[0][i] = (1.0 - pole[i]) * x[i] + pole[i] * past1[0][i];
			for (int s = 0; s < ROOM_EQ_SECTIONS; ++s)
				section(sections[s], now[s], past1[s], past2[s], past1[s + 1], past2[s + 1], now[s + 1]);
			for (int i = 0; i < PATHS; ++i)
				x[i] = now[ROOM_EQ_SECTIONS][i];
		}

	private:
		static constexpr int WIDTH = (PATHS + 3) / 4 * 4; // whole vectors, whatever the processor's
		using Values = double[WIDTH];
		struct Section
		{
			Values b0, b1, b2, a1, a2;
		};

		static void section(const Section &c, const double *__restrict x, const double *__restrict x1, const double *__restrict x2,
							const double *__restrict y1, const double *__restrict y2, double *__restrict y)
		{
			for (int i = 0; i < WIDTH; ++i)
				y[i] = c.b0[i] * x[i] + c.b1[i] * x1[i] + c.b2[i] * x2[i] - c.a1[i] * y1[i] - c.a2[i] * y2[i];
		}

		alignas(32) Values pole;
		alignas(32) Section sections[ROOM_EQ_SECTIONS];
		// What enters each section, which is also what leaves the one before it, at the last three samples.
		alignas(32) Values signals[3][ROOM_EQ_SECTIONS + 1];
		int newest = 0;
	};
}

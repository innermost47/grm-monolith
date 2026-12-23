// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// One sample of a bank of modes, the arrays side by side: q'' damped, pushed by `force` through `at` and by `coupling` through
	// `heard`, and by whatever else drives each of them (`extra`, none: nullptr). `heard` slides toward `aim` meanwhile.
	struct ModalStep
	{
		int count;
		const double *a1, *a2, *b, *radius, *at, *aim, *extra;
		double *q, *before, *heard;
		double force, coupling, smoothing;
	};

	// What an exciter feels of the bank for the coming sample, `steps` of the modes ahead.
	struct ModalLook
	{
		int count, steps;
		const double *a1, *a2, *b, *radius, *at, *q, *before, *heard;
		double coupling;
	};
	struct ModalPoint
	{
		double moved, yields, displacement, came; // free travel, travel for a newton, where it is, travel of the sample before
	};

	// Modes that turn on themselves: x and v of each, a circle that shrinks.
	struct ModalTurn
	{
		int count;
		const double *cosine, *sine, *port, *heard;
		double *x, *v;
	};

	// The inner loops of the modal engine, four modes at a time. The sums are gathered in four parts whatever the processor, so
	// that a narrow one gives the same sound as a wide one, to the last bit.
	struct ModalKernels
	{
		double (*dot)(int count, const double *a, const double *b);
		// Several rows against the same modes; the rows are `stride` apart.
		void (*dots)(int rows, int stride, int count, const double *row, const double *x, double *out);
		// x += amount row; returns what it adds to the sum of heard x.
		double (*push)(int count, const double *row, double amount, double *x, const double *heard);
		void (*shift)(int count, const double *row, double amount, double *x, double *y); // x and y -= amount row
		double (*step)(const ModalStep &step);											  // the travel heard
		ModalPoint (*look)(const ModalLook &look);
		double (*turn)(const ModalTurn &turn, double &heard); // the sum of port x; adds heard v
		// y = b0 x + b1 x1 + b2 x2 - a1 y1 - a2 y2, one filter a lane; `count` a multiple of four.
		void (*biquads)(int count, const double *coefficients, int stride, const double *x, const double *x1, const double *x2,
						const double *y1, const double *y2, double *y);

		static const ModalKernels &get() { return *best; } // the widest this processor has
		static const ModalKernels &narrow();
		static const ModalKernels *wide(); // nullptr where there is none

	private:
		static const ModalKernels *const best;
	};
}

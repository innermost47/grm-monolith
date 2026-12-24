// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <memory>
#include "core/simd/ModalKernels.h"

namespace instrument
{
	// The motion of strings nobody plays, mode by mode, side by side: only what a bridge feels of them.
	class PassiveModes
	{
	public:
		explicit PassiveModes(int capacity) : values(std::make_unique<double[]>(static_cast<std::size_t>(ROWS * capacity))), rows(capacity) {}

		void set(int i, double cosine, double sine, double port)
		{
			at(COSINE)[i] = cosine;
			at(SINE)[i] = sine;
			at(PORT)[i] = port;
		}
		void still(int from, int count)
		{
			std::fill_n(at(X) + from, count, 0.0);
			std::fill_n(at(V) + from, count, 0.0);
		}
		void soften(int from, int count, double by)
		{
			for (int k = from; k < from + count; ++k)
			{
				at(X)[k] *= by;
				at(V)[k] *= by;
			}
		}
		// Holds the bridge so much more, and goes on pushing it as before.
		void lean(int from, int count, double by)
		{
			for (int k = from; k < from + count; ++k)
				at(PORT)[k] *= by;
			soften(from, count, 1.0 / by);
		}
		// One sample. Returns the force on the bridge; adds to `sound` what `heard` takes of their speeds.
		double advance(int from, int count, const double *heard, double &sound)
		{
			return ModalKernels::get().turn({count, at(COSINE) + from, at(SINE) + from, at(PORT) + from, heard, at(X) + from, at(V) + from}, sound);
		}
		double advance(int from, int count) // unheard
		{
			double none = 0.0;
			return advance(from, count, at(PORT) + from, none);
		}
		void kick(int from, int count, const double *shape, double impulse)
		{
			for (int k = 0; k < count; ++k)
				at(V)[from + k] += impulse * shape[k];
		}
		void move(int from, int count, double distance)
		{
			auto *x = at(X) + from;
			const auto *port = at(PORT) + from;
			for (int k = 0; k < count; ++k)
				x[k] -= port[k] * distance;
		}
		double energy(int from, int count) const
		{
			double sum = 0.0;
			for (int k = from; k < from + count; ++k)
				sum += x(k) * x(k) + v(k) * v(k);
			return 0.5 * sum;
		}
		double cosine(int i) const { return at(COSINE)[i]; }
		double sine(int i) const { return at(SINE)[i]; }
		double port(int i) const { return at(PORT)[i]; }
		double x(int i) const { return at(X)[i]; }
		double v(int i) const { return at(V)[i]; }

	private:
		enum Row { COSINE, SINE, PORT, X, V, ROWS };
		double *at(Row row) { return values.get() + row * rows; }
		const double *at(Row row) const { return values.get() + row * rows; }
		std::unique_ptr<double[]> values;
		int rows;
	};
}

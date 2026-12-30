// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include "core/engine/CoreConstants.hpp"
#include "core/piano/PianoConstants.hpp"
#include "models/bodies/BodyModuleParams.hpp"
#include "models/engine/ModeBuffer.hpp"

namespace instrument
{
	// Each order occupies a contiguous group, even when two adjacent
	// orders overlap. Equal hammer and pickup weights preserve a unit port.
	class PianoUnison
	{
	public:
		// On a continuous pitch change across a course boundary, project the
		// old coherent component onto the new normalized vector of ones.
		// Walk backwards when expanding so unread orders are never overwritten.
		// `alike` holds what the wires of a course have in common, `shared` what they share out: their motion, and what it gives.
		static int remap(int count, int from, int to, std::initializer_list<double *> alike, std::initializer_list<double *> shared)
		{
			const int orders = std::min(count / from, BANK_MODE_CAPACITY / to);
			const double scale = 1.0 / std::sqrt(static_cast<double>(from * to));
			for (int i = 0; i < orders; ++i)
			{
				const int order = to > from ? orders - 1 - i : i;
				for (double *values : alike)
				{
					const double one = values[order * from];
					std::fill_n(values + order * to, to, one);
				}
				for (double *values : shared)
				{
					double sum = 0.0;
					for (int j = 0; j < from; ++j)
						sum += values[order * from + j];
					std::fill_n(values + order * to, to, sum * scale);
				}
			}
			for (double *values : shared)
				if (orders * to < count)
					std::fill(values + orders * to, values + count, 0.0);
			return orders * to;
		}

		static void expand(const BodyModuleParams &p, const ModeBuffer &wire, ModeBuffer &out)
		{
			if (wire.count == 0)
				return;
			const int size = p.piano.strings;
			const double scale = 1.0 / std::sqrt(static_cast<double>(size));
			const double edge = p.piano.halfSpan * std::exp2(0.5 * p.detune / CENTS_PER_OCTAVE);
			const double first = wire.items[0].f;
			for (int k = 0; k < wire.count && out.count + size <= MAX_RAW_MODES; ++k)
			{
				const auto &mode = wire.items[k];
				// Changing tension shifts f_n squared by n² times the change
				// in f_1 squared. The bending contribution stays unchanged.
				const double ideal = first * (k + 1);
				const double square = ideal * ideal;
				const double high = std::sqrt(mode.f * mode.f + square * (edge * edge - 1.0));
				if (high >= out.upperHz)
					break;
				const double low = std::sqrt(mode.f * mode.f + square * (1.0 / (edge * edge) - 1.0));
				auto push = [&](double f)
				{
					out.push({f, mode.at_e * scale, mode.at_p * scale, mode.extraDecay});
				};
				push(low);
				if (size == piano::MAX_STRINGS)
					push(mode.f);
				push(high);
			}
		}

		// Invert I + g 11' once per group. The resulting damper removes
		// energy only from the sum of velocities, leaving differences free.
		static double projection(double rate, double dt, int size)
		{
			const double g = rate * dt;
			return g / (1.0 + size * g);
		}

		template <int Size>
		static double step(double *now, double *previous, const double *a1, const double *a2,
						   const double *b, double drive, double damper, double projection)
		{
			double next[Size];
			double sum = 0.0;
			for (int j = 0; j < Size; ++j)
			{
				next[j] = damper * (a1[j] * now[j] - damper * a2[j] * previous[j]) + b[j] * drive;
				sum += next[j] - damper * damper * previous[j];
			}
			const double correction = projection * sum;
			double delta = 0.0;
			for (int j = 0; j < Size; ++j)
			{
				previous[j] = now[j];
				now[j] = next[j] - correction;
				delta += now[j] - previous[j];
			}
			return delta;
		}
	};
}

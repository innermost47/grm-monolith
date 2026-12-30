// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/recording/TakeResampler.h"
#include <cmath>
#include <numeric>
#include "core/recording/RecordingConstants.hpp"

namespace instrument
{
	namespace
	{
		// The modified Bessel function of order 0, by its series.
		double bessel(double x)
		{
			double sum = 1.0, term = 1.0;
			for (int k = 1; term > 1.0e-12 * sum; ++k)
			{
				term *= (0.5 * x / k) * (0.5 * x / k);
				sum += term;
			}
			return sum;
		}
	}

	TakeResampler::TakeResampler(double from, double to)
	{
		const auto in = juce::jmax<juce::int64>(1, std::llround(from)), out = juce::jmax<juce::int64>(1, std::llround(to)), shared = std::gcd(in, out);
		step = in / shared;
		parts = out / shared;
		const double lower = juce::jmin(1.0, to / from), cut = EDGE * lower; // as a part of half the rate of the take
		reach = static_cast<int>(std::ceil(HALF / lower));
		const int width = 2 * reach;
		curve.resize(static_cast<std::size_t>((PHASES + 1) * width));
		const double pi = juce::MathConstants<double>::pi, whole = bessel(SHAPE);
		for (int phase = 0; phase <= PHASES; ++phase)
		{
			float *row = curve.data() + phase * width;
			double sum = 0.0;
			for (int i = 0; i < width; ++i)
			{
				const double at = i - reach + 1 - static_cast<double>(phase) / PHASES, edge = at / reach;
				const double sinc = std::abs(at) < 1.0e-9 ? cut : std::sin(pi * cut * at) / (pi * at);
				const double value = std::abs(edge) >= 1.0 ? 0.0 : sinc * bessel(SHAPE * std::sqrt(1.0 - edge * edge)) / whole;
				row[i] = static_cast<float>(value);
				sum += value;
			}
			for (int i = 0; i < width; ++i) // the same level at each phase
				row[i] = static_cast<float>(row[i] / sum);
		}
		append(nullptr, reach - 1); // silence before its first frame
		place = reach - 1;
	}

	void TakeResampler::append(const juce::AudioBuffer<float> *more, int frames)
	{
		if (count + frames > held.getNumSamples())
			held.setSize(recording::CHANNELS, count + frames + recording::BLOCK, true);
		for (int c = 0; c < recording::CHANNELS; ++c)
			if (more != nullptr)
				held.copyFrom(c, count, *more, c, 0, frames);
			else
				held.clear(c, count, frames);
		count += frames;
	}

	void TakeResampler::feed(const juce::AudioBuffer<float> &more, int frames)
	{
		drop();
		append(&more, frames);
		left += frames * parts;
	}

	void TakeResampler::finish() { append(nullptr, reach); }

	void TakeResampler::drop()
	{
		const int behind = place - (reach - 1);
		if (behind <= 0)
			return;
		count -= behind;
		place -= behind;
		for (int c = 0; c < recording::CHANNELS; ++c)
			std::memmove(held.getWritePointer(c), held.getReadPointer(c, behind), sizeof(float) * static_cast<std::size_t>(count));
	}

	int TakeResampler::make(juce::AudioBuffer<float> &into, int start, int most)
	{
		const int width = 2 * reach;
		int made = 0;
		for (; made < most && left > 0 && place + reach < count; ++made)
		{
			const double phase = static_cast<double>(beyond) / static_cast<double>(parts) * PHASES;
			const int row = static_cast<int>(phase); // below PHASES: `beyond` is below `parts`
			const float slope = static_cast<float>(phase - row);
			const float *low = curve.data() + row * width, *high = low + width;
			for (int c = 0; c < recording::CHANNELS; ++c)
			{
				const float *from = held.getReadPointer(c, place - (reach - 1));
				float sum = 0.0f, next = 0.0f;
				for (int i = 0; i < width; ++i)
				{
					sum += from[i] * low[i];
					next += from[i] * high[i];
				}
				into.setSample(c, start + made, sum + slope * (next - sum));
			}
			beyond += step;
			place += static_cast<int>(beyond / parts);
			beyond %= parts;
			left -= step;
		}
		return made;
	}
}

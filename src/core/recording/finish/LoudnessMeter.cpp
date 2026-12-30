// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/recording/finish/LoudnessMeter.h"
#include <algorithm>
#include <cmath>
#include "models/recording/TakeLevels.hpp"

namespace instrument
{
	namespace
	{
		constexpr double PI = 3.14159265358979323846;
		constexpr double OFFSET = -0.691, ABSOLUTE_GATE = -70.0, RELATIVE_GATE = -10.0; // dB, of the standard
		constexpr int WINDOW = 4;														// steps: 400 ms, that overlap by three quarters
		double told(double energy) { return energy > 0.0 ? OFFSET + 10.0 * std::log10(energy) : TakeLevels::SILENCE; }
	}

	double LoudnessMeter::Filter::pass(double x, std::size_t c)
	{
		const double y = b0 * x + z1[c];
		z1[c] = b1 * x - a1 * y + z2[c];
		z2[c] = b2 * x - a2 * y;
		return y;
	}

	// The standard gives its two filters at 48 kHz: these are the curves they come from, at any rate.
	LoudnessMeter::LoudnessMeter(double rate) : step(static_cast<int>(std::lround(0.1 * rate)))
	{
		{
			const double k = std::tan(PI * 1681.974450955533 / rate), q = 0.7071752369554196, vh = std::pow(10.0, 3.999843853973347 / 20.0), vb = std::pow(vh, 0.4996667741545416), a0 = 1.0 + k / q + k * k;
			head = {(vh + vb * k / q + k * k) / a0, 2.0 * (k * k - vh) / a0, (vh - vb * k / q + k * k) / a0, 2.0 * (k * k - 1.0) / a0, (1.0 - k / q + k * k) / a0};
		}
		{
			const double k = std::tan(PI * 38.13547087602444 / rate), q = 0.5003270373238773, a0 = 1.0 + k / q + k * k;
			low = {1.0, -2.0, 1.0, 2.0 * (k * k - 1.0) / a0, (1.0 - k / q + k * k) / a0};
		}
	}

	void LoudnessMeter::add(const float *left, const float *right, int frames)
	{
		for (int at = 0; at < frames; at += CHUNK)
		{
			const float *const sound[2]{left + at, right + at};
			look(sound, std::min(CHUNK, frames - at));
		}
	}

	void LoudnessMeter::look(const float *const sound[2], int frames)
	{
		for (int i = 0; i < frames; ++i)
		{
			for (std::size_t c = 0; c < 2; ++c)
			{
				const double weighted = low.pass(head.pass(sound[c][i], c), c);
				energy += weighted * weighted;
			}
			if (++filled == step)
			{
				steps.push_back(energy / step);
				energy = 0.0;
				filled = 0;
			}
		}
		constexpr int BEFORE = TruePeak::TAPS - 1;
		std::array<float, CHUNK> peaks{};
		for (std::size_t c = 0; c < 2; ++c)
		{
			auto &room = held[c];
			std::copy(sound[c], sound[c] + frames, room.begin() + BEFORE);
			float most = 0.0f;
			for (int i = 0; i < BEFORE + frames; ++i)
				most = std::max(most, std::abs(room[static_cast<std::size_t>(i)]));
			if (most * eye.most() > highest) // or none of it can be higher than what was found
				eye.find(room.data(), frames, peaks.data());
			std::copy(room.begin() + frames, room.begin() + frames + BEFORE, room.begin());
		}
		highest = std::max(highest, *std::max_element(peaks.begin(), peaks.begin() + frames));
	}

	double LoudnessMeter::peak() const { return highest > 1.0e-6f ? 20.0 * std::log10(highest) : TakeLevels::SILENCE; }

	double LoudnessMeter::loudness() const
	{
		std::vector<double> blocks;
		if (steps.size() < WINDOW) // shorter than one window: what there is of it
		{
			double all = energy;
			for (const double one : steps)
				all += one * step;
			const double frames = static_cast<double>(steps.size()) * step + filled;
			return std::max(TakeLevels::SILENCE, told(frames > 0.0 ? all / frames : 0.0));
		}
		for (std::size_t i = 0; i + WINDOW <= steps.size(); ++i)
			blocks.push_back(0.25 * (steps[i] + steps[i + 1] + steps[i + 2] + steps[i + 3]));
		const auto mean = [&](double gate)
		{
			double sum = 0.0;
			int count = 0;
			for (const double one : blocks)
				if (told(one) > gate)
				{
					sum += one;
					++count;
				}
			return count > 0 ? told(sum / count) : TakeLevels::SILENCE;
		};
		const double first = mean(ABSOLUTE_GATE);
		return first <= TakeLevels::SILENCE ? TakeLevels::SILENCE : mean(std::max(ABSOLUTE_GATE, first + RELATIVE_GATE));
	}
}

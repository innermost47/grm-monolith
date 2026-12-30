// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <vector>
#include "core/recording/finish/TruePeak.h"

namespace instrument
{
	// How loud a whole piece is heard (ITU-R BS.1770-4: weighted as the head hears, its silences left out), and its true peak.
	class LoudnessMeter
	{
	public:
		explicit LoudnessMeter(double sampleRate);
		void add(const float *left, const float *right, int frames);
		double loudness() const; // LUFS, TakeLevels::SILENCE when there is nothing
		double peak() const;	 // dB, of the wave between the samples

	private:
		struct Filter // of the second order
		{
			double b0, b1, b2, a1, a2;
			std::array<double, 2> z1{}, z2{};
			double pass(double x, std::size_t channel);
		};
		static constexpr int CHUNK = 512;
		void look(const float *const sound[2], int frames);

		Filter head, low;
		const int step; // frames, of a tenth of a second
		int filled = 0;
		double energy = 0.0;
		std::vector<double> steps;
		TruePeak eye;
		std::array<std::array<float, TruePeak::TAPS - 1 + CHUNK>, 2> held{};
		float highest = 0.0f;
	};
}

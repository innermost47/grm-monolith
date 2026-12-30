// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <vector>
#include "core/recording/finish/TruePeak.h"
#include "models/recording/FinishSettings.hpp"

namespace instrument
{
	// The last stage of a take, the same for the ear and for the file: evens it out, brings it to its loudness, and never lets its true
	// peak over the ceiling. It sees what comes a moment ahead, so it turns down before a stroke and not after. With nothing to do, what
	// goes through is untouched, to the last bit. It never allocates once it is prepared.
	class TakeFinisher
	{
	public:
		void prepare(double sampleRate);
		void set(const FinishSettings &settings, bool atOnce); // otherwise it glides there
		void process(float *left, float *right, int frames, float *gains = nullptr); // gains: what each frame that comes out was given
		int latency() const { return late; } // frames

	private:
		static constexpr int CHUNK = 256, BEFORE = TruePeak::TAPS - 1;
		static constexpr int PERIOD = 16; // frames between two looks at the level: the gain is a straight line between them
		void even(float *const sound[2], int frames);
		void limit(float *const sound[2], int frames, float *gains);
		double slope() const; // of what goes over
		void think();
		void calmDown();

		double rate = 48000.0;
		FinishSettings goal, now;

		// What evens it out.
		double power = 0.0, level = 0.0, reduction = 0.0;
		float from = 1.0f, to = 1.0f;
		int phase = 0;

		// What holds the peaks. The least gain that is asked for in a window, that comes back slowly, then two means of it: it is always
		// down in time, without a corner.
		struct Mean
		{
			std::vector<double> held;
			double sum = 0.0;
			std::size_t at = 0;
			double pass(double x);
			void fill(double x);
		};
		struct Asked
		{
			double gain;
			long long until;
		};
		TruePeak eye;
		std::array<std::array<float, BEFORE + CHUNK>, 2> held{};
		std::array<std::vector<float>, 2> delay;
		std::vector<float> path;		 // the gain of each frame that waits
		std::array<float, CHUNK> given{}; // and of those that come in
		std::size_t place = 0;
		std::vector<Asked> queue; // a ring, the least first
		std::size_t first = 0, count = 0;
		long long time = 0, calm = 0;
		double coming = 1.0; // back up
		Mean one, two;
		int window = 0, late = 0;
		bool resting = true;
	};
}

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <juce_audio_basics/juce_audio_basics.h>
#include "models/engine/LoadReading.hpp"

namespace instrument
{
	// Measures what every audio block costs. Late blocks are those the audio driver counts when the application owns it;
	// inside a host the driver is out of sight, and they are those that took longer than they last.
	class LoadGauge
	{
	public:
		void prepare(double sampleRate, int blockSize) { measurer.reset(sampleRate, blockSize); }

		// Lives as long as the block it measures, on the audio thread.
		struct Block
		{
			Block(LoadGauge &gauge, int samples) : timer(gauge.measurer, samples) {}
			juce::AudioProcessLoadMeasurer::ScopedTimer timer;
		};

		double share() const { return measurer.getLoadAsProportion(); } // of the last blocks; any thread

		// Message thread.
		std::function<int()> driverCount; // of the audio device, when there is one to ask
		LoadReading read() const { return {share(), juce::jmax(0, count() - forgotten)}; }
		void forget() { forgotten = count(); }

	private:
		int count() const { return driverCount ? driverCount() : measurer.getXRunCount(); }
		juce::AudioProcessLoadMeasurer measurer;
		int forgotten = 0;
	};
}

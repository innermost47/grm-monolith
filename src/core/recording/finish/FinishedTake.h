// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/recording/TakeStream.h"
#include "core/recording/finish/FinishedPeaks.h"
#include "core/recording/finish/TakeFinisher.h"

namespace instrument
{
	// A take as it is once it is finished, from its first frame to its last, at any rate: what is measured and what is exported.
	class FinishedTake
	{
	public:
		FinishedTake(std::unique_ptr<juce::AudioFormatReader> file, std::shared_ptr<const TakeProgram> program, double sampleRate, const FinishSettings &finish);
		int read(juce::AudioBuffer<float> &into, int frames); // fewer at its end
		void draw(FinishedPeaks &shape) { drawn = &shape; } // while it is read, at its own rate
		std::int64_t length() const { return whole; }		  // frames, at that rate

	private:
		static double rateOf(const std::unique_ptr<juce::AudioFormatReader> &file) { return file->sampleRate; }
		std::int64_t whole;
		TakeStream stream;
		TakeFinisher finisher;
		const bool plain; // nothing to do
		int ahead = 0, behind = 0;
		FinishedPeaks *drawn = nullptr;
		std::vector<float> gains;
	};
}

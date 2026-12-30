// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <juce_audio_formats/juce_audio_formats.h>
#include "models/recording/TakeProgram.hpp"

namespace instrument
{
	// Reads a take as its program says, at its own rate: what is played and what is exported come from here. Where two parts meet, one
	// leaves while the other comes: a cut is never heard as a click.
	class TakeReader
	{
	public:
		TakeReader(std::unique_ptr<juce::AudioFormatReader> file, std::shared_ptr<const TakeProgram> program, std::int64_t start = 0);

		int read(juce::AudioBuffer<float> &into, int frames); // fewer at its end
		double rate() const { return file->sampleRate; }
		std::int64_t place() const { return at; } // the next frame, in what is heard

	private:
		struct Leaving
		{
			std::int64_t from = 0;
			double gain = 0.0; // of the fades, where it left
			int length = 0, done = 0;
			bool silent = false;
		};
		void leave(const TakeProgram::Part &part, std::int64_t from, std::int64_t next);
		std::size_t partAt(std::int64_t place, std::int64_t &start) const;
		double gainAt(std::int64_t place) const;

		std::unique_ptr<juce::AudioFormatReader> file;
		const std::shared_ptr<const TakeProgram> program;
		const std::int64_t length;
		const int joint; // frames
		TakeFades edges; // the fades, and at least a joint where the take is cut
		std::int64_t at;
		Leaving leaving;
		juce::AudioBuffer<float> tail;
	};
}

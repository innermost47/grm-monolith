// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/recording/TakeReader.h"
#include "core/recording/RecordingConstants.hpp"

namespace instrument
{
	TakeReader::TakeReader(std::unique_ptr<juce::AudioFormatReader> from, std::shared_ptr<const TakeProgram> its, std::int64_t start)
		: file(std::move(from)), program(std::move(its)), length(program->length()), joint(juce::jmax(1, juce::roundToInt(recording::GLIDE_SECONDS * file->sampleRate))), edges(program->fades), at(juce::jlimit<std::int64_t>(0, length, start)), tail(recording::CHANNELS, joint)
	{
		if (program->parts.empty())
			return;
		// A take that nobody touched is read as it is, to the last bit.
		if (program->parts.front().from > 0)
			edges.in = juce::jmax<std::int64_t>(edges.in, joint);
		if (program->parts.back().to < file->lengthInSamples)
			edges.out = juce::jmax<std::int64_t>(edges.out, joint);
	}

	double TakeReader::gainAt(std::int64_t place) const { return edges.gain(place, length); }

	std::size_t TakeReader::partAt(std::int64_t place, std::int64_t &start) const
	{
		start = 0;
		std::size_t i = 0;
		for (; i + 1 < program->parts.size() && place >= start + program->parts[i].to - program->parts[i].from; ++i)
			start += program->parts[i].to - program->parts[i].from;
		return i;
	}

	// What was playing goes on under what comes, as long as the next part is there to cover it.
	void TakeReader::leave(const TakeProgram::Part &part, std::int64_t from, std::int64_t next)
	{
		leaving = {from, gainAt(at), static_cast<int>(juce::jmin<std::int64_t>(joint, next)), 0, part.silent};
		if (leaving.silent)
			tail.clear();
		else
			file->read(&tail, 0, leaving.length, from, true, true); // silence beyond the end of the file
	}

	int TakeReader::read(juce::AudioBuffer<float> &into, int frames)
	{
		int done = 0;
		while (done < frames && length > 0)
		{
			const bool loops = program->loops(at);
			const auto end = loops ? juce::jmin(program->loopTo, length) : length;
			if (at >= end)
				break;
			std::int64_t start = 0;
			const auto index = partAt(at, start);
			const auto &part = program->parts[index];
			const auto source = part.from + at - start;
			const int run = static_cast<int>(juce::jmin<std::int64_t>(frames - done, end - at, part.to - source));
			if (part.silent)
				into.clear(done, run);
			else
				file->read(&into, done, run, source, true, true);
			const bool faded = edges.in > 0 || edges.out > 0;
			for (int i = 0; i < run; ++i)
			{
				const float gain = faded ? static_cast<float>(gainAt(at + i)) : 1.0f;
				const bool mixed = leaving.done < leaving.length;
				const float comes = mixed ? static_cast<float>(leaving.done) / static_cast<float>(leaving.length) : 1.0f;
				if (gain != 1.0f || mixed)
					for (int c = 0; c < recording::CHANNELS; ++c)
					{
						float &one = *into.getWritePointer(c, done + i);
						one = one * gain * comes + (mixed ? tail.getSample(c, leaving.done) * static_cast<float>(leaving.gain) * (1.0f - comes) : 0.0f);
					}
				leaving.done += mixed;
			}
			at += run;
			done += run;

			if (loops && at >= end)
			{
				std::int64_t first = 0;
				const auto &back = program->parts[partAt(program->loopFrom, first)];
				const auto next = juce::jmin(end - program->loopFrom, first + back.to - back.from - program->loopFrom);
				if (next > 0 && (source + run != back.from + program->loopFrom - first))
					leave(part, source + run, next);
				at = program->loopFrom;
			}
			else if (source + run == part.to && index + 1 < program->parts.size())
			{
				const auto &next = program->parts[index + 1];
				leave(part, part.to, juce::jmin(next.to - next.from, end - at));
			}
		}
		return done;
	}
}

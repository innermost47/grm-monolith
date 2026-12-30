// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/recording/finish/FinishedTake.h"
#include <cmath>

namespace instrument
{
	FinishedTake::FinishedTake(std::unique_ptr<juce::AudioFormatReader> file, std::shared_ptr<const TakeProgram> program, double sampleRate, const FinishSettings &finish)
		: whole(std::llround(static_cast<double>(program->length()) * sampleRate / rateOf(file))), stream(std::make_unique<TakeReader>(std::move(file), program), sampleRate), plain(finish.isNone() && finish.ceiling >= FinishSettings::OPEN)
	{
		if (plain)
			return;
		finisher.prepare(sampleRate);
		finisher.set(finish, true);
		ahead = behind = finisher.latency();
	}

	int FinishedTake::read(juce::AudioBuffer<float> &into, int frames)
	{
		if (plain)
			return stream.read(into, frames);
		for (;;)
		{
			int some = stream.read(into, frames);
			if (const int silence = juce::jmin(behind, frames - some); silence > 0) // its end: what is still inside comes out
			{
				for (int c = 0; c < into.getNumChannels(); ++c)
					into.clear(c, some, silence);
				some += silence;
				behind -= silence;
			}
			gains.resize(static_cast<std::size_t>(frames));
			finisher.process(into.getWritePointer(0), into.getWritePointer(1), some, gains.data());
			if (const int first = juce::jmin(ahead, some); drawn != nullptr && some > first)
				drawn->add(into.getReadPointer(0, first), into.getReadPointer(1, first), gains.data() + first, some - first);
			if (ahead == 0 || some == 0)
				return some;
			const int early = juce::jmin(ahead, some);
			ahead -= early;
			if (some == early)
				continue;
			for (int c = 0; c < into.getNumChannels(); ++c)
				std::memmove(into.getWritePointer(c), into.getReadPointer(c, early), sizeof(float) * static_cast<std::size_t>(some - early));
			if (some < frames)
				return some - early;
			// The first block is as long as the others: a shorter one would say that it is over.
			juce::AudioBuffer<float> rest(into.getNumChannels(), early);
			const int more = read(rest, early);
			for (int c = 0; c < into.getNumChannels(); ++c)
				into.copyFrom(c, some - early, rest, c, 0, more);
			return some - early + more;
		}
	}
}

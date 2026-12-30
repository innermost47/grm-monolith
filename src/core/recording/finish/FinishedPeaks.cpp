// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/recording/finish/FinishedPeaks.h"
#include <algorithm>
#include <cmath>

namespace instrument
{
	namespace
	{
		constexpr double FAINT = 0.02; // of a fade: under that, what is behind it can no longer be told
		constexpr int FINEST = 16;		 // frames: the closest look has about as many under a pixel
		constexpr std::int64_t MOST = 1 << 19; // peaks: three minutes of the finest at 48 kHz, a few megabytes
		constexpr float ROOM = 16.0f;	 // over the full scale: under a fade, what is far too loud alone is not when it is heard

		int stepOf(std::int64_t frames)
		{
			int step = FINEST;
			while (frames / step > MOST)
				step *= 2;
			return step;
		}
	}

	FinishedPeaks::FinishedPeaks(std::shared_ptr<const TakeProgram> its, std::int64_t recorded)
		: each(stepOf(recorded)), program(std::move(its)), length(program->length()), ladder(recorded, each), gains(static_cast<std::size_t>(recorded / each + 1)), tops(gains.size())
	{
	}

	void FinishedPeaks::add(const float *left, const float *right, const float *given, int frames)
	{
		const bool fades = program->fades.in > 0 || program->fades.out > 0;
		for (int i = 0; i < frames && part < program->parts.size(); ++i, ++at)
		{
			const auto &now = program->parts[part];
			const auto place = now.from + at - start;
			if (!now.silent)
			{
				const float back = fades ? static_cast<float>(1.0 / std::max(FAINT, program->fades.gain(at, length))) : 1.0f;
				const float l = back * std::abs(left[i]), r = back * std::abs(right[i]), top = std::max(l, r);
				ladder.put(0, place, l / ROOM);
				ladder.put(1, place, r / ROOM);
				if (const auto chunk = static_cast<std::size_t>(place / each); top >= tops[chunk])
				{
					tops[chunk] = top;
					gains[chunk] = given[i];
				}
			}
			if (place + 1 == now.to)
			{
				start += now.to - now.from;
				++part;
			}
		}
	}

	void FinishedPeaks::close(float louder)
	{
		more = louder;
		ladder.raise(0, static_cast<std::int64_t>(gains.size()) * each);
		tops = {};
	}

	float FinishedPeaks::highest(int channel, std::int64_t from, std::int64_t to, float bare) const
	{
		if (to - from >= 2 * each)
			return more * ROOM * ladder.highest(channel, from, to);
		// Closer than its peaks: the recording, with the gain it was given there.
		return more * bare * gains[static_cast<std::size_t>(std::clamp<std::int64_t>((from + to) / (2 * each), 0, static_cast<std::int64_t>(gains.size()) - 1))];
	}
}

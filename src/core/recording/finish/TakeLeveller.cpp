// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/recording/finish/TakeLeveller.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include "core/recording/RecordingConstants.hpp"
#include "core/recording/TakeLibrary.h"
#include "core/recording/finish/FinishedPeaks.h"
#include "core/recording/finish/FinishedTake.h"
#include "core/recording/finish/LoudnessMeter.h"

namespace instrument
{
	TakeLevels TakeLeveller::find(const TakeRecipe &recipe, const Going &going)
	{
		bool whole = true;
		struct Heard
		{
			double loudness, peak;
			std::shared_ptr<FinishedPeaks> shape;
		};
		const auto hear = [&](const FinishSettings &finish) -> Heard
		{
			auto file = whole ? TakeLibrary::reader(recipe.take) : nullptr;
			if (file == nullptr || file->sampleRate <= 0.0)
			{
				whole = false;
				return {TakeLevels::SILENCE, TakeLevels::SILENCE, nullptr};
			}
			const double rate = file->sampleRate;
			auto shape = finish.isNone() ? nullptr : std::make_shared<FinishedPeaks>(recipe.program, file->lengthInSamples);
			FinishedTake take(std::move(file), recipe.program, rate, finish);
			if (shape != nullptr)
				take.draw(*shape);
			LoudnessMeter meter(rate);
			juce::AudioBuffer<float> block(recording::CHANNELS, recording::BLOCK);
			for (int some = recording::BLOCK; some == recording::BLOCK;)
			{
				if (!(whole = going()))
					break;
				some = take.read(block, recording::BLOCK);
				meter.add(block.getReadPointer(0), block.getReadPointer(1), some);
			}
			return {meter.loudness(), meter.peak(), shape};
		};

		const auto draw = [](TakeLevels &levels, const Heard &heard, double more)
		{
			if (heard.shape != nullptr)
				heard.shape->close(static_cast<float>(std::pow(10.0, more / 20.0)));
			levels.shape = heard.shape;
		};
		if (recipe.levels.known && !recipe.polish.isNone())
		{
			auto levels = recipe.levels;
			draw(levels, hear(FinishSettings::of(recipe.polish, levels)), 0.0);
			levels.known = levels.drawn = whole;
			return levels;
		}

		TakeLevels levels;
		const auto bare = hear({0.0, 0.0, 0.0, FinishSettings::OPEN});
		levels.before = levels.after = bare.loudness;
		levels.peak = bare.peak;
		if (!recipe.polish.isNone() && whole && bare.loudness > TakeLevels::SILENCE)
		{
			const double goal = recipe.polish.loudness == TakeLoudness::AsPlayed ? bare.loudness : goalOf(recipe.polish.loudness).lufs;
			const double compress = recipe.polish.compress;
			const auto evened = compress > 0.0 ? hear({compress, bare.loudness, 0.0, FinishSettings::OPEN}) : bare;
			levels.gain = std::clamp(goal - evened.loudness, -MOST, MOST);
			levels.after = evened.loudness + levels.gain;
			levels.peak = evened.peak + levels.gain;
			draw(levels, evened, levels.gain);
			// Under the ceiling, a gain is a gain. Over it, what is held back is given again, as long as it brings something.
			if (levels.peak > FinishSettings::CEILING)
			{
				double before = 0.0, given = levels.gain, slope = 1.0;
				for (int i = 0; i < TRIES && whole; ++i)
				{
					const auto now = hear({compress, bare.loudness, levels.gain, FinishSettings::CEILING});
					levels.after = now.loudness;
					levels.peak = now.peak;
					draw(levels, now, 0.0);
					const double missing = goal - now.loudness;
					if (i > 0 && levels.gain != given)
						slope = std::clamp((now.loudness - before) / (levels.gain - given), LEAST, 1.0); // the ceiling takes its share
					const double next = std::clamp(levels.gain + missing / slope, -MOST, MOST);
					if (std::abs(missing) < CLOSE || next == levels.gain || i + 1 == TRIES)
						break;
					before = now.loudness;
					given = std::exchange(levels.gain, next);
				}
			}
		}
		levels.known = levels.drawn = whole;
		return levels;
	}
}

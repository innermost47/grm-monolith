// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include "core/feel/InputEar.h"

namespace instrument
{
	// The ear on what the hands play on a track. The key tells the moment, to the sample; how firm, how bright, how it swells is heard in the
	// sound, as for an audio input: a light keyboard and a heavy one give the same phrase. Neither allocates nor waits.
	class HandEar
	{
	public:
		struct Heard
		{
			float level = 0.0f, stroke = 0.0f, growth = 0.0f; // see HeardMoment
			bool drowned = false;							  // it was played, and nothing tells it from what already rang
			double at = 0.0, quarter = 0.0, key = 0.0;		  // when the key went down, and its force
		};

		void prepare(double rate) { ear.prepare(rate); }
		void reset()
		{
			ear.reset();
			left = right = 0.0f;
			owed = false;
		}
		void press(double at, double quarter, double velocity)
		{
			if (owed) // fingers that land together are one stroke
				return;
			owed = true;
			started = at;
			beat = quarter;
			force = velocity;
			windows = 0;
			ear.press();
		}
		void add(double l, double r)
		{
			left += static_cast<float>(l);
			right += static_cast<float>(r);
		}
		void collect()
		{
			ear.collect(left, right);
			left = right = 0.0f;
		}
		Heard measure()
		{
			const auto one = ear.measure(HEARING);
			// A note that starts is an attack, and swells only once it is there.
			Heard heard{ear.rises() ? 0.0f : one.level, 0.0f, 0.0f, false, started, beat, force};
			const float risen = std::max(one.stroke, one.growth);
			if (!owed)
				heard.growth = risen;
			else if (risen > 0.0f)
			{
				heard.stroke = risen;
				owed = false;
			}
			else if (!ear.waits() && ++windows >= feel::EAR_RISE_WINDOWS)
			{
				heard.drowned = one.level > 0.0f; // else it made no sound at all: nobody heard it
				owed = false;
			}
			return heard;
		}

	private:
		// Its colour is brought to the scale of the hand with the rest (feel::GIVEN), and counts no more than that of an input.
		inline static const FeelInput HEARING{1.0f, FeelInput::amplitude(feel::HAND_THRESHOLD_DB), 1.0f, feel::TONE_SHARE / static_cast<float>(feel::GIVEN)};
		InputEar ear{true};
		float left = 0.0f, right = 0.0f;
		bool owed = false;
		int windows = 0;
		double started = 0.0, beat = 0.0, force = 0.0;
	};
}

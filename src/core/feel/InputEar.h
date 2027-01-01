// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "core/feel/FeelConstants.hpp"
#include "models/feel/FeelInput.hpp"
#include "models/feel/HeardMoment.hpp"

namespace instrument
{
	// One ear per audio input. It listens in octaves, as an accompanist does: a string that still rings
	// low cannot hide the note plucked above it. It never touches the sound it hears.
	class InputEar
	{
	public:
		// byKeys: a key says when each stroke starts (press), the sound says all the rest.
		InputEar() : InputEar(false) {}
		explicit InputEar(bool byKeys) : keyed(byKeys) {}

		void press() { pressed = feel::EAR_LATE_WINDOWS; }
		bool waits() const { return pressed > 0; }
		bool rises() const { return rise > 0; }

		void prepare(double rate)
		{
			if (rate == sampleRate)
				return;
			sampleRate = rate;
			for (int b = 0; b < OCTAVES; ++b)
			{
				const double centre = feel::EAR_LOWEST * static_cast<double>(1 << b);
				const bool audible = centre < 0.45 * rate;
				const double g = audible ? std::tan(PI * centre / rate) : 0.0;
				const double k = 1.0 / feel::EAR_SHARPNESS;
				const double a = 1.0 / (1.0 + g * (g + k));
				first[b] = static_cast<float>(a);
				second[b] = static_cast<float>(g * a);
				turn[b] = static_cast<float>(g);
				gain[b] = audible ? static_cast<float>(k) : 0.0f;
			}
			reset();
		}

		void reset()
		{
			sides.fill({});
			peaks.fill(0.0f);
			floors.fill(0.0f);
			usual.fill(0.0f);
			for (auto &window : past)
				window.fill(0.0f);
			rising.fill(false);
			rise = pressed = 0;
			struck = tone = darkest = brightest = 0.0f;
			settling = feel::COLOUR_SETTLING;
		}

		// Both channels are heard apart: a wide stereo source must not cancel itself out.
		void collect(float left, float right)
		{
			follow(sides[0], left);
			if (right != left || sides[1].awake)
				follow(sides[1], right);
			peaks[WHOLE] = std::max({peaks[WHOLE], std::abs(left), std::abs(right)});
		}

		// Closes a window: how loud, how bright, and whether something was struck in it.
		HeardMoment measure(const FeelInput &setting)
		{
			HeardMoment heard;
			const float whole = peaks[WHOLE];
			const bool sounding = whole > setting.threshold;
			listenToColour(sounding);
			heard.colour = colour();
			heard.level = setting.effort(whole, heard.colour);

			// A note lifts several octaves at once, breath and beating strings lift them one by one.
			std::array<bool, BANDS> leaps{};
			float surprise = 0.0f;
			for (int b = 0; b < BANDS && sounding; ++b)
			{
				if (peaks[b] <= setting.threshold || peaks[b] <= whole * feel::EAR_REACH)
					continue;
				// Faster than its own ringing, and than two strings that beat together.
				const float before = std::max({floors[b], past.back()[b], feel::EAR_SILENCE});
				const float climb = std::max(0.0f, std::log(peaks[b] / before));
				const float leap = climb - feel::EAR_WAVERING - feel::EAR_DOUBT * usual[b];
				usual[b] += feel::EAR_HABIT * (std::min(climb, feel::EAR_USUAL_MOST) - usual[b]);
				leaps[b] = leap > 0.0f;
				surprise += std::max(0.0f, leap);
			}
			const bool started = keyed ? pressed > 0 && sounding : rise == 0 && surprise > feel::EAR_SURPRISE;
			pressed = started ? 0 : std::max(0, pressed - 1);
			if (started)
			{
				rise = keyed ? feel::KEYED_RISE_WINDOWS : feel::EAR_RISE_WINDOWS;
				struck = 0.0f;
				rising.fill(false);
			}
			for (int b = 0; b < BANDS && rise > 0; ++b)
				rising[b] = rising[b] || leaps[b];
			if (rise > 0)
			{
				struck = std::max(struck, stroke());
				const float effort = setting.effort(struck, heard.colour);
				(started ? heard.stroke : heard.growth) = effort;
				if (--rise == 0)
					rising.fill(false);
			}

			for (int b = 0; b < BANDS; ++b)
				floors[b] = sounding ? std::max(peaks[b], floors[b] * feel::INPUT_DECAY) : peaks[b];
			std::rotate(past.begin(), past.end() - 1, past.end());
			past.front() = peaks;
			peaks.fill(0.0f);
			return heard;
		}

	private:
		static constexpr int OCTAVES = feel::EAR_OCTAVES, BANDS = OCTAVES + 1, WHOLE = OCTAVES;
		using Octaves = std::array<float, OCTAVES>;
		using Bands = std::array<float, BANDS>;

		// Two band passes in a row for each octave, all the octaves at once.
		struct Side
		{
			std::array<Octaves, 2> fast{}, slow{};
			bool awake = false;
		};

		void follow(Side &side, float sample)
		{
			side.awake |= sample != 0.0f;
			if (!side.awake)
				return;
			Octaves sound;
			sound.fill(sample);
			for (int stage = 0; stage < 2; ++stage)
			{
				auto &fast = side.fast[stage];
				auto &slow = side.slow[stage];
				for (int b = 0; b < OCTAVES; ++b)
				{
					const float push = sound[b] - slow[b];
					const float band = first[b] * fast[b] + second[b] * push;
					const float low = slow[b] + turn[b] * band;
					fast[b] = 2.0f * band - fast[b];
					slow[b] = 2.0f * low - slow[b];
					sound[b] = gain[b] * band;
				}
			}
			for (int b = 0; b < OCTAVES; ++b)
				peaks[b] = std::max(peaks[b], std::abs(sound[b]));
		}

		// The octaves that leapt together make the strength of the stroke. After silence the whole sound leaps.
		float stroke() const
		{
			if (rising[WHOLE])
				return peaks[WHOLE];
			float power = 0.0f;
			for (int b = 0; b < OCTAVES; ++b)
				if (rising[b])
					power += peaks[b] * peaks[b];
			return std::min(std::sqrt(power), peaks[WHOLE]);
		}

		void listenToColour(bool sounding)
		{
			if (!sounding)
				return;
			float sum = 0.0f, height = 0.0f;
			for (int b = 0; b < OCTAVES; ++b)
			{
				sum += peaks[b];
				height += peaks[b] * static_cast<float>(b);
			}
			if (sum <= 0.0f)
				return;
			const float now = height / sum;
			tone = settling == feel::COLOUR_SETTLING ? now : tone + feel::COLOUR_GLIDE * (now - tone);
			if (settling > 0)
			{
				--settling;
				darkest = brightest = tone;
			}
			const float centre = 0.5f * (darkest + brightest);
			darkest = std::min(tone, darkest + feel::COLOUR_FORGETTING * (centre - darkest));
			brightest = std::max(tone, brightest + feel::COLOUR_FORGETTING * (centre - brightest));
		}

		// A source is only compared with itself: a bass is not a dull guitar.
		float colour() const
		{
			const float reach = std::max(0.5f * (brightest - darkest), feel::COLOUR_REACH);
			return std::clamp((tone - 0.5f * (darkest + brightest)) / reach, -1.0f, 1.0f);
		}

		double sampleRate = 0.0;
		Octaves first{}, second{}, turn{}, gain{};
		std::array<Side, 2> sides{};
		Bands peaks{}, floors{}, usual{}; // usual: how much each octave climbs by itself, so that breath and tremolo stop surprising
		std::array<Bands, feel::EAR_PAST_WINDOWS> past{};
		std::array<bool, BANDS> rising{};
		const bool keyed;
		int rise = 0, pressed = 0, settling = feel::COLOUR_SETTLING;
		float struck = 0.0f, tone = 0.0f, darkest = 0.0f, brightest = 0.0f;
	};
}

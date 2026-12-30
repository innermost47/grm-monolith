// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/recording/finish/TakeFinisher.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace instrument
{
	namespace
	{
		constexpr double LOOK = 0.002, BACK = 0.12;							 // s: how far ahead it sees, how it comes back up
		constexpr double LISTEN = 0.008, ATTACK = 0.015, RELEASE = 0.18;	 // s: a stroke keeps its head
		constexpr double UNDER = 4.0, DEEPER = 14.0, RATIO = 3.0, KNEE = 10.0; // dB from the loudness of the take, then its share of the knob; one more to one at most: four
		constexpr double GLIDE = 0.04;										 // s: a knob that turns
		double amplitude(double dB) { return std::pow(10.0, dB / 20.0); }
	}

	double TakeFinisher::Mean::pass(double x)
	{
		sum += x - held[at];
		held[at] = x;
		at = at + 1 == held.size() ? 0 : at + 1;
		return sum / static_cast<double>(held.size());
	}

	void TakeFinisher::Mean::fill(double x)
	{
		std::fill(held.begin(), held.end(), x);
		sum = x * static_cast<double>(held.size());
	}

	void TakeFinisher::prepare(double sampleRate)
	{
		rate = sampleRate;
		const int half = std::max(8, static_cast<int>(std::lround(0.5 * LOOK * rate)));
		window = 2 * half - 1; // two means one after the other
		one.held.assign(static_cast<std::size_t>(half), 1.0);
		two.held.assign(static_cast<std::size_t>(half), 1.0);
		late = TruePeak::BEHIND + window - 1;
		for (auto &side : delay)
			side.assign(static_cast<std::size_t>(late), 0.0f);
		path.assign(static_cast<std::size_t>(late), 1.0f);
		for (auto &side : held)
			side.fill(0.0f);
		queue.assign(static_cast<std::size_t>(window) + 2, {});
		place = 0;
		power = reduction = 0.0;
		level = 0.0;
		phase = 0;
		time = 0;
		calmDown();
		set(goal, true);
	}

	void TakeFinisher::calmDown()
	{
		first = count = 0;
		coming = 1.0;
		one.at = two.at = 0;
		one.fill(1.0);
		two.fill(1.0);
		resting = true;
		calm = 0;
	}

	void TakeFinisher::set(const FinishSettings &settings, bool atOnce)
	{
		goal = settings;
		if (!atOnce)
			return;
		now = goal;
		from = to = static_cast<float>(amplitude(now.gain - reduction));
	}

	double TakeFinisher::slope() const { return RATIO * now.compress / (1.0 + RATIO * now.compress); }

	// Every PERIOD frames: what the gain is on its way to.
	void TakeFinisher::think()
	{
		const double each = PERIOD / rate, glide = 1.0 - std::exp(-each / GLIDE);
		const auto go = [&](double &value, double target) { value = std::abs(target - value) < 1.0e-4 ? target : value + glide * (target - value); };
		go(now.compress, goal.compress);
		go(now.level, goal.level);
		go(now.gain, goal.gain);
		go(now.ceiling, goal.ceiling);

		level += (1.0 - std::exp(-each / LISTEN)) * (power / PERIOD - level);
		power = 0.0;
		double wanted = 0.0;
		if (now.compress > 0.0)
		{
			const double over = 10.0 * std::log10(level + 1.0e-12) - (now.level + UNDER - DEEPER * now.compress), bent = std::clamp(over + 0.5 * KNEE, 0.0, KNEE);
			wanted = slope() * (over > 0.5 * KNEE ? over : bent * bent / (2.0 * KNEE));
		}
		reduction += (1.0 - std::exp(-each / (wanted > reduction ? ATTACK : RELEASE))) * (wanted - reduction);
		if (reduction < 1.0e-6 && wanted <= 0.0)
			reduction = 0.0;
		from = to;
		to = now.gain == 0.0 && reduction == 0.0 ? 1.0f : static_cast<float>(amplitude(now.gain - reduction));
	}

	void TakeFinisher::even(float *const sound[2], int frames)
	{
		for (int i = 0; i < frames; ++i)
		{
			const double high = std::max(std::abs(sound[0][i]), std::abs(sound[1][i]));
			power += high * high;
			const float gain = from == to ? to : from + (to - from) * static_cast<float>(phase + 1) / static_cast<float>(PERIOD);
			sound[0][i] *= gain;
			sound[1][i] *= gain;
			given[static_cast<std::size_t>(i)] = gain;
			if (++phase == PERIOD)
			{
				phase = 0;
				think();
			}
		}
	}

	void TakeFinisher::limit(float *const sound[2], int frames, float *gains)
	{
		const float ceiling = static_cast<float>(amplitude(now.ceiling));
		std::array<float, CHUNK> peaks{};
		bool high = false;
		for (std::size_t c = 0; c < 2; ++c)
		{
			auto &room = held[c];
			std::copy(sound[c], sound[c] + frames, room.begin() + BEFORE);
			float most = 0.0f;
			for (int i = 0; i < BEFORE + frames; ++i)
				most = std::max(most, std::abs(room[static_cast<std::size_t>(i)]));
			// Without any polish the samples alone are held: a take that was not touched stays what it is.
			if (goal.ceiling >= 0.0 && now.ceiling >= 0.0)
			{
				for (int i = 0; i < frames && most > ceiling; ++i)
					peaks[static_cast<std::size_t>(i)] = std::max(peaks[static_cast<std::size_t>(i)], std::abs(room[static_cast<std::size_t>(i + BEFORE - TruePeak::BEHIND)]));
				high |= most > ceiling;
			}
			else if (most * eye.most() > ceiling)
			{
				eye.find(room.data(), frames, peaks.data());
				high = true;
			}
			std::copy(room.begin() + frames, room.begin() + frames + BEFORE, room.begin());
		}
		if (high && resting)
			resting = false;

		for (int i = 0; i < frames; ++i)
		{
			float gain = 1.0f;
			if (!resting)
			{
				const float peak = peaks[static_cast<std::size_t>(i)];
				const double asked = peak > ceiling ? static_cast<double>(ceiling) / peak : 1.0;
				while (count > 0 && queue[(first + count - 1) % queue.size()].gain >= asked)
					--count;
				queue[(first + count++) % queue.size()] = {asked, time + window};
				while (queue[first].until < time)
				{
					first = (first + 1) % queue.size();
					--count;
				}
				++time;
				coming = std::min(queue[first].gain, coming + (1.0 - coming) * (1.0 / (BACK * rate)));
				if (coming > 1.0 - 1.0e-7)
					coming = 1.0;
				calm = coming == 1.0 ? calm + 1 : 0;
				gain = static_cast<float>(two.pass(one.pass(coming)));
				if (calm > 2 * window && !high)
					calmDown();
			}
			for (std::size_t c = 0; c < 2; ++c)
				sound[c][i] = std::exchange(delay[c][place], sound[c][i]) * gain;
			const float before = std::exchange(path[place], given[static_cast<std::size_t>(i)]);
			if (gains != nullptr)
				gains[i] = before * gain;
			place = place + 1 == delay[0].size() ? 0 : place + 1;
		}
	}

	void TakeFinisher::process(float *left, float *right, int frames, float *gains)
	{
		for (int at = 0; at < frames; at += CHUNK)
		{
			float *const sound[2]{left + at, right + at};
			const int some = std::min(CHUNK, frames - at);
			even(sound, some);
			limit(sound, some, gains != nullptr ? gains + at : nullptr);
		}
	}
}

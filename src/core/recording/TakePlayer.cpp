// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/recording/TakePlayer.h"
#include <cmath>
#include "core/recording/RecordingConstants.hpp"
#include "core/recording/TakeLibrary.h"

namespace instrument
{
	void TakePlayer::prepare(double sampleRate)
	{
		if (rate.exchange(sampleRate) != sampleRate && playing() != juce::File())
			stop();
	}

	void TakePlayer::play(const juce::File &take, std::shared_ptr<const TakeProgram> program, std::int64_t start, const FinishSettings &finish)
	{
		{
			const std::lock_guard lock(guard);
			wanted = {take, std::move(program), start, finish};
			asked.fetch_add(1);
		}
		if (!isThreadRunning())
			startThread(juce::Thread::Priority::high);
		notify();
	}

	void TakePlayer::polish(const FinishSettings &finish)
	{
		const std::lock_guard lock(guard);
		wanted.finish = finish;
	}

	void TakePlayer::stop()
	{
		if (isThreadRunning())
			play({});
	}

	void TakePlayer::release()
	{
		if (!isThreadRunning())
			return;
		stop();
		const auto mine = asked.load();
		constexpr int PATIENCE = 160; // times EVERY_MS: both decks, when no audio runs
		for (int i = 0; i < PATIENCE && done.load() != mine; ++i)
			juce::Thread::sleep(recording::EVERY_MS);
	}

	juce::File TakePlayer::playing() const
	{
		const std::lock_guard lock(guard);
		return wanted.take;
	}

	std::int64_t TakePlayer::place() const
	{
		const std::lock_guard lock(guard);
		if (wanted.take == juce::File() || done.load() != asked.load())
			return wanted.start;
		const double each = takeRate.load() / juce::jmax(1.0, rate.load());
		const std::int64_t now = wanted.start + std::llround(static_cast<double>(decks[static_cast<std::size_t>(at.load())].heard()) * each);
		if (wanted.program == nullptr)
			return now;
		const auto from = wanted.program->loopFrom, to = wanted.program->loopTo;
		return wanted.program->loops(wanted.start) && now >= to ? from + (now - to) % (to - from) : juce::jmin(now, wanted.program->length());
	}

	void TakePlayer::run()
	{
		while (!threadShouldExit())
		{
			Order order;
			bool fresh = false;
			{
				const std::lock_guard lock(guard);
				if ((fresh = answered != asked.load()))
				{
					answered = asked.load();
					order = wanted;
				}
				else if (wanted.take != juce::File())
					front().polish(wanted.finish);
			}
			if (fresh)
			{
				obey(order);
				done.store(answered);
				continue;
			}
			if (front().fill())
				continue;
			if (back().isOpen() && back().hasLeft())
				back().close();
			if (front().isOpen() && front().isOver())
			{
				const std::lock_guard lock(guard);
				if (answered == asked.load())
				{
					wanted = {};
					front().close(); // its file is free again
				}
			}
			wait(recording::EVERY_MS);
		}
		for (auto &deck : decks)
			deck.close();
	}

	void TakePlayer::obey(const Order &order)
	{
		std::unique_ptr<TakeReader> reader;
		if (order.take != juce::File() && rate.load() > 0.0)
			if (auto file = TakeLibrary::reader(order.take); file != nullptr && file->sampleRate > 0.0)
			{
				takeRate.store(file->sampleRate);
				auto program = order.program;
				if (program == nullptr)
				{
					TakeProgram whole;
					whole.parts.push_back({0, file->lengthInSamples, false});
					program = std::make_shared<const TakeProgram>(std::move(whole));
				}
				reader = std::make_unique<TakeReader>(std::move(file), std::move(program), order.start);
			}
		if (reader != nullptr)
		{
			back().open(std::move(reader), rate.load(), order.finish);
			front().leave();
			back().enter();
			at.store(1 - at.load());
			return;
		}
		for (auto &deck : decks)
			deck.leave();
		for (auto &deck : decks)
			deck.close();
		const std::lock_guard lock(guard);
		if (answered == asked.load())
			wanted = {};
	}

	void TakePlayer::render(float *left, float *right, int frames)
	{
		const float target = covers.load() && (decks[0].sounds() || decks[1].sounds()) ? 0.0f : 1.0f;
		if (others != target || others < 1.0f)
		{
			const float step = 1.0f / static_cast<float>(juce::jmax(1.0, recording::COVER_SECONDS * rate.load()));
			for (int i = 0; i < frames; ++i)
			{
				others = target > others ? juce::jmin(target, others + step) : juce::jmax(target, others - step);
				const float heard = static_cast<float>(TakeFades::curve(others));
				left[i] *= heard;
				if (right != nullptr)
					right[i] *= heard;
			}
		}
		for (auto &deck : decks)
			deck.render(left, right, frames);
	}
}

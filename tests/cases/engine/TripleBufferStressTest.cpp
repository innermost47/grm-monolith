// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/engine/TripleBufferStressTest.h"
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <thread>
#include "core/engine/TripleBuffer.hpp"

namespace grmtest
{
	namespace
	{
		constexpr std::uint64_t PUBLISH_COUNT = 2000000;
		constexpr int PAYLOAD_WORDS = 64;

		struct Payload
		{
			std::uint64_t sequence;
			std::uint64_t words[PAYLOAD_WORDS];
		};

		std::uint64_t signature(std::uint64_t sequence, int word)
		{
			return sequence * 0x9E3779B97F4A7C15ull + static_cast<std::uint64_t>(word);
		}
	}

	bool TripleBufferStressTest::run()
	{
		instrument::TripleBuffer<Payload> exchange;
		std::atomic<bool> producerDone{false};

		std::thread producer([&]
							 {
			for (std::uint64_t n = 1; n <= PUBLISH_COUNT; ++n)
			{
				auto &slot = exchange.writeSlot();
				slot.sequence = n;
				for (int w = 0; w < PAYLOAD_WORDS; ++w)
					slot.words[w] = signature(n, w);
				exchange.publish();
			}
			producerDone.store(true); });

		std::uint64_t lastSeen = 0;
		std::uint64_t consumed = 0;
		std::uint64_t tornValues = 0;
		std::uint64_t outOfOrder = 0;

		auto consumeOnce = [&]
		{
			const Payload *p = exchange.consume();
			if (p == nullptr)
				return;
			++consumed;
			for (int w = 0; w < PAYLOAD_WORDS; ++w)
			{
				if (p->words[w] != signature(p->sequence, w))
				{
					++tornValues;
					break;
				}
			}
			if (p->sequence <= lastSeen)
				++outOfOrder;
			lastSeen = p->sequence;
		};

		while (!producerDone.load())
			consumeOnce();
		producer.join();
		consumeOnce();

		std::printf("consumed %llu values, last %llu/%llu, torn %llu, out of order %llu\n",
					static_cast<unsigned long long>(consumed), static_cast<unsigned long long>(lastSeen),
					static_cast<unsigned long long>(PUBLISH_COUNT), static_cast<unsigned long long>(tornValues),
					static_cast<unsigned long long>(outOfOrder));

		return tornValues == 0 && outOfOrder == 0 && lastSeen == PUBLISH_COUNT && consumed > 1;
	}
}

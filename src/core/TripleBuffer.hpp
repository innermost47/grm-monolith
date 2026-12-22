// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include <type_traits>

namespace instrument
{
	// Wait-free single-producer / single-consumer "latest value" exchange.
	// Three preallocated slots: the producer writes into its private slot then publishes it,
	// the consumer grabs the most recent published slot. No allocation, no lock, no deletion,
	// so the consumer side is safe on the audio thread.
	template <typename T>
	class TripleBuffer
	{
		static_assert(std::is_trivially_copyable_v<T>, "TripleBuffer requires a trivially copyable type");

	public:
		// Producer side: slot owned by the producer until publish().
		T &writeSlot() { return slots[writeIndex]; }

		// Producer side: makes the write slot the latest value.
		void publish()
		{
			const int previous = middle.exchange(writeIndex | FRESH_FLAG, std::memory_order_acq_rel);
			writeIndex = previous & INDEX_MASK;
		}

		// Consumer side: returns the latest published value, or nullptr if nothing new since the last call.
		const T *consume()
		{
			if ((middle.load(std::memory_order_relaxed) & FRESH_FLAG) == 0)
				return nullptr;
			const int previous = middle.exchange(readIndex, std::memory_order_acq_rel);
			readIndex = previous & INDEX_MASK;
			return &slots[readIndex];
		}

		// Consumer side: the value consume() last gave.
		const T &held() const { return slots[readIndex]; }

	private:
		static constexpr int INDEX_MASK = 0x3;
		static constexpr int FRESH_FLAG = 0x4;

		T slots[3]{};
		std::atomic<int> middle{1};
		int writeIndex = 0;
		int readIndex = 2;
	};
}

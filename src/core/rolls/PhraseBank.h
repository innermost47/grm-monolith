// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include <memory>
#include <mutex>
#include <vector>
#include "core/engine/CoreConstants.hpp"
#include "models/sequencer/PatternId.hpp"
#include "models/rolls/Phrase.hpp"

namespace instrument
{
	// The phrases of every pattern. The interface (and the host's session thread) publishes immutable
	// phrases under a lock. The audio thread reads them without lock nor allocation: it announces the phrase it
	// uses, and a replaced phrase is only freed, by the writer, once it is no longer announced.
	class PhraseBank
	{
	public:
		PhraseBank() = default;
		PhraseBank(const std::atomic<int> &keyRoot, const std::atomic<int> &keyScale) : root(&keyRoot), scale(&keyScale) {}
		void retune();
		using Shared = std::shared_ptr<const Phrase>; // nullptr: the pattern has no phrase

		Shared get(PatternId id) const;
		// The phrase, or an untouched one to start from.
		Phrase edit(PatternId id) const;
		void set(PatternId id, Phrase phrase);	// written, or chosen, by somebody
		void draw(PatternId id, Phrase phrase); // its notes are those of the dice, until somebody changes them
		void lend(PatternId id, Phrase phrase); // what a blank pattern opens in: it is still blank
		void restore(PatternId id, Shared phrase);

		bool isLent(PatternId id) const { return borrowed[slot(id)].load(); }
		// The three lanes consulted at control rate, without reacquiring a playing phrase.
		bool notesLocked(PatternId id) const { return protectedLane<NOTE_LANE>(id); }
		bool forceLocked(PatternId id) const { return protectedLane<LfoForce>(id); }
		bool hardnessLocked(PatternId id) const { return protectedLane<LfoHardness>(id); }
		bool hasNotes(PatternId id) const { return populated[slot(id)].load(std::memory_order_acquire); }
		bool holds(PatternId id) const { return live[slot(id)].load() != nullptr && !isLent(id); }

		// Whether the pattern is played from its phrase (any thread, no lock).
		bool enabled(PatternId id) const { return playing[slot(id)].load(std::memory_order_acquire); }

		// Whether that phrase is a drone: one breath, or one string, that goes on.
		bool drones(PatternId id) const { return holding[slot(id)].load(std::memory_order_acquire); }

		// Whether its curves are heard, over the steps or not.
		bool moves(PatternId id) const { return moving[slot(id)].load(std::memory_order_acquire); }

		// Audio thread only. Valid until the next acquire for the same track.
		const Phrase *acquire(PatternId id);
		void release(int track) { announced[static_cast<std::size_t>(track)].store(nullptr); }

	private:
		const std::atomic<int> *root = nullptr, *scale = nullptr;
		void prepare(Phrase &phrase) const;
		void publish(PatternId id, Shared phrase);
		static std::size_t slot(PatternId id) { return static_cast<std::size_t>(id.index()); }
		mutable std::mutex lock;
		std::array<Shared, PatternId::COUNT> phrases;
		std::array<std::atomic<const Phrase *>, PatternId::COUNT> live{};
		std::array<std::atomic<bool>, PatternId::COUNT> playing{}, moving{}, borrowed{}, populated{}, holding{};
		std::array<std::atomic<unsigned>, PatternId::COUNT> protection{};
		template <int Lane> bool protectedLane(PatternId id) const
		{
			return (protection[slot(id)].load(std::memory_order_acquire) & (1u << Lane)) != 0;
		}
		std::array<std::atomic<const Phrase *>, SEQ_TRACKS> announced{};
		std::vector<Shared> retired;
	};
}

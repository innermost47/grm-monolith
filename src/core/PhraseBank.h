// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include <memory>
#include <mutex>
#include <vector>
#include "core/CoreConstants.hpp"
#include "models/Phrase.hpp"

namespace instrument
{
	// The phrases of every scene and track. The interface (and the host's session thread) publishes immutable
	// phrases under a lock. The audio thread reads them without lock nor allocation: it announces the phrase it
	// uses, and a replaced phrase is only freed, by the writer, once it is no longer announced.
	class PhraseBank
	{
	public:
		using Shared = std::shared_ptr<const Phrase>; // nullptr: the track has no phrase

		Shared get(int scene, int track) const;
		// The phrase, or an untouched one to start from.
		Phrase edit(int scene, int track) const;
		void set(int scene, int track, Phrase phrase);
		void restore(int scene, int track, Shared phrase);
		void clear(int scene);

		// Whether the track plays its phrase in this scene (any thread, no lock).
		bool enabled(int scene, int track) const { return playing[slot(scene, track)].load(std::memory_order_acquire); }

		// Whether its curves are heard, over the steps or not.
		bool moves(int scene, int track) const { return moving[slot(scene, track)].load(std::memory_order_acquire); }

		// Audio thread only. Valid until the next acquire for the same track.
		const Phrase *acquire(int scene, int track);
		void release(int track) { announced[static_cast<std::size_t>(track)].store(nullptr); }

	private:
		static std::size_t slot(int scene, int track) { return static_cast<std::size_t>(scene * SEQ_TRACKS + track); }
		mutable std::mutex lock;
		std::array<Shared, SEQ_SCENES * SEQ_TRACKS> phrases;
		std::array<std::atomic<const Phrase *>, SEQ_SCENES * SEQ_TRACKS> live{};
		std::array<std::atomic<bool>, SEQ_SCENES * SEQ_TRACKS> playing{}, moving{};
		std::array<std::atomic<const Phrase *>, SEQ_TRACKS> announced{};
		std::vector<Shared> retired;
	};
}

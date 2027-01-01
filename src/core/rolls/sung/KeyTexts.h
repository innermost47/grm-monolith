// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include <memory>
#include <vector>
#include "core/engine/CoreConstants.hpp"
#include "models/speech/KeyText.hpp"

namespace instrument
{
	// The words the keys of each module sing, and where they are in them. The interface publishes a text; the audio thread reads it without lock
	// nor allocation, as the phrases (PhraseBank): what it announces is only freed once it no longer does.
	class KeyTexts
	{
	public:
		static constexpr int NONE = -1;
		using Shared = std::shared_ptr<const KeyText>;

		// Interface.
		void set(int module, Shared text);
		const Shared &get(int module) const { return texts[static_cast<std::size_t>(module)]; }
		void go(int module, int syllable) { asked[static_cast<std::size_t>(module)].store(syllable); } // the next key says that one
		int now(int module) const { return said[static_cast<std::size_t>(module)].load(std::memory_order_relaxed); } // that a key holds, or NONE
		int next(int module) const;
		unsigned turns(int module) const { return rounds[static_cast<std::size_t>(module)].load(std::memory_order_relaxed); } // how many times the text has come to its end

		// Audio thread.
		const KeyText *acquire(int module); // until release()
		void release(int module) { announced[static_cast<std::size_t>(module)].store(nullptr); }
		int wanted(int module) { return asked[static_cast<std::size_t>(module)].exchange(NONE); }
		void tell(int module, int now, int next);

	private:
		std::array<Shared, NUM_MODULES> texts;
		std::vector<Shared> retired;
		std::array<std::atomic<const KeyText *>, NUM_MODULES> live{}, announced{};
		std::array<std::atomic<int>, NUM_MODULES> asked{NONE, NONE, NONE, NONE}, said{NONE, NONE, NONE, NONE}, coming{};
		std::array<std::atomic<unsigned>, NUM_MODULES> rounds{};
	};
}

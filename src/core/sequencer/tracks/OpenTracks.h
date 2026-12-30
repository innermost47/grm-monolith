// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include "core/modules/PlaceConstants.hpp"

namespace instrument
{
	// Which tracks of the sequencer are open, the others being folded on a line. Until a hand opens or folds one, it is that of the
	// module that is worked on. A single one goes on following it; several, or none, stay as the hand left them.
	class OpenTracks
	{
	public:
		static constexpr int AS_CHOSEN = 0, BY_HAND = 1 << place::PLAYED, END = 2 * BY_HAND; // what is kept: one bit a track, under BY_HAND

		OpenTracks(std::atomic<int> &state, const std::atomic<int> &module, int howMany) : kept(state), chosen(module), tracks(howMany) {}

		unsigned open() const; // one bit each
		bool isOpen(int track) const { return (open() >> track & 1u) != 0; }
		int count() const;
		void set(int track, bool toOpen);
		void setAll(bool toOpen) { keep(toOpen ? (1u << tracks) - 1u : 0u); }
		void hold() { keep(open()); } // before a track is chosen from the sequencer: nothing moves under the hand
		void follow();				  // another module was chosen elsewhere

	private:
		void keep(unsigned shown) { kept.store(BY_HAND | static_cast<int>(shown)); }

		std::atomic<int> &kept;
		const std::atomic<int> &chosen;
		const int tracks;
	};
}

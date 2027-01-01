// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include <cstdint>
#include <vector>
#include "models/midi/MidiLink.hpp"

namespace instrument
{
	// Which controls move which things: as many for one thing, and as many things for one control, as there is room for.
	// The interface and the audio thread both write here; nothing is locked between them, and nothing is allocated where sound is made.
	class MidiLinks
	{
	public:
		static constexpr int ROOM = 256;

		MidiLinks() { clear(); }

		// Any thread.
		bool add(MidiLink link); // false when it is there already, or when there is no room left: nothing else goes for it
		MidiLink at(int slot) const { return unpacked(links[static_cast<std::size_t>(slot)].load(std::memory_order_relaxed)); }
		int firstOf(int target) const; // its control, or -1
		int countOf(int target) const;

		// Interface.
		std::vector<int> controlsOf(int target) const;
		std::vector<MidiLink> all() const;
		void set(const std::vector<MidiLink> &wanted);
		void setRange(MidiLink link); // of one that is there
		void rebind(int from, int to); // another control does all that this one did
		void remove(MidiLink link); // whatever its range
		void forget(int target);
		void clear();

	private:
		// One word, so that a link is never read half written: the target, the control, then its range. 0 for none.
		using Packed = std::uint64_t;
		static constexpr int STEPS_BITS = 16, CONTROL_BITS = 18, TARGET_BITS = 13, HIGH_AT = STEPS_BITS, TURNED_AT = 2 * STEPS_BITS, CONTROL_AT = TURNED_AT + 1, TARGET_AT = CONTROL_AT + CONTROL_BITS;
		static_assert(TARGET_AT + TARGET_BITS <= 64);
		static constexpr Packed TIE = ~((Packed{1} << CONTROL_AT) - 1);
		static Packed packed(MidiLink link);
		static MidiLink unpacked(Packed link);
		static_assert(std::atomic<Packed>::is_always_lock_free);
		std::array<std::atomic<Packed>, ROOM> links;
	};
}

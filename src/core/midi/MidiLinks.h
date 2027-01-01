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
		void remove(MidiLink link);
		void forget(int target);
		void clear();

	private:
		using Packed = std::uint64_t; // 0 for none
		static constexpr int TARGET_AT = 32;
		static Packed packed(MidiLink link) { return static_cast<Packed>(link.target + 1) << TARGET_AT | static_cast<std::uint32_t>(link.control); }
		static MidiLink unpacked(Packed link) { return link == 0 ? MidiLink{} : MidiLink{static_cast<int>(link >> TARGET_AT) - 1, static_cast<int>(link & 0xffffffffu)}; }
		static_assert(std::atomic<Packed>::is_always_lock_free);
		std::array<std::atomic<Packed>, ROOM> links;
	};
}

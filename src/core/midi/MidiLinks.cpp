// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/midi/MidiLinks.h"
#include <algorithm>
#include <cmath>

namespace instrument
{
	namespace
	{
		constexpr float STEPS = 65535.0f;
		std::uint64_t stepOf(float share) { return static_cast<std::uint64_t>(std::lround(std::clamp(share, 0.0f, 1.0f) * STEPS)); }
		float shareOf(std::uint64_t step) { return static_cast<float>(step & 0xffff) / STEPS; }
	}

	MidiLinks::Packed MidiLinks::packed(MidiLink link)
	{
		return static_cast<Packed>(link.target + 1) << TARGET_AT | static_cast<Packed>(link.control) << CONTROL_AT | static_cast<Packed>(link.reversed) << TURNED_AT | stepOf(link.high) << HIGH_AT | stepOf(link.low);
	}

	MidiLink MidiLinks::unpacked(Packed link)
	{
		if (link == 0)
			return {};
		return {static_cast<int>(link >> TARGET_AT) - 1, static_cast<int>(link >> CONTROL_AT & ((1 << CONTROL_BITS) - 1)), shareOf(link), shareOf(link >> HIGH_AT), (link >> TURNED_AT & 1) != 0};
	}

	bool MidiLinks::add(MidiLink link)
	{
		if (!link.isSet() || link.target + 1 >= 1 << TARGET_BITS || link.control >= 1 << CONTROL_BITS)
			return false;
		const auto wanted = packed(link);
		if (std::any_of(links.begin(), links.end(), [wanted](const auto &one) { return ((one.load() ^ wanted) & TIE) == 0; }))
			return false;
		for (auto &one : links)
			if (Packed none = 0; one.compare_exchange_strong(none, wanted))
				return true;
		return false;
	}

	int MidiLinks::firstOf(int target) const
	{
		for (int i = 0; i < ROOM; ++i)
			if (const auto link = at(i); link.target == target && link.isSet())
				return link.control;
		return -1;
	}

	int MidiLinks::countOf(int target) const
	{
		int count = 0;
		for (int i = 0; i < ROOM; ++i)
			count += at(i).isSet() && at(i).target == target;
		return count;
	}

	std::vector<int> MidiLinks::controlsOf(int target) const
	{
		std::vector<int> controls;
		for (const auto &link : all())
			if (link.target == target)
				controls.push_back(link.control);
		return controls;
	}

	std::vector<MidiLink> MidiLinks::all() const
	{
		std::vector<MidiLink> found;
		for (int i = 0; i < ROOM; ++i)
			if (const auto link = at(i); link.isSet())
				found.push_back(link);
		// Two tables that say the same are the same, whatever slots they use.
		std::stable_sort(found.begin(), found.end(), [](const auto &a, const auto &b) { return a.target < b.target; });
		return found;
	}

	void MidiLinks::set(const std::vector<MidiLink> &wanted)
	{
		for (int i = 0; i < ROOM; ++i)
			links[static_cast<std::size_t>(i)].store(i < static_cast<int>(wanted.size()) && wanted[static_cast<std::size_t>(i)].isSet() ? packed(wanted[static_cast<std::size_t>(i)]) : 0);
	}

	void MidiLinks::setRange(MidiLink link)
	{
		const auto wanted = packed(link);
		for (auto &one : links)
			if (auto there = one.load(); link.isSet() && ((there ^ wanted) & TIE) == 0 && one.compare_exchange_strong(there, wanted))
				return;
	}

	void MidiLinks::rebind(int from, int to)
	{
		const auto before = all();
		for (auto link : before)
		{
			if (link.control != from || from == to)
				continue;
			remove(link);
			link.control = to;
			add(link); // one that is there already keeps its own range
		}
	}

	void MidiLinks::remove(MidiLink link)
	{
		const auto wanted = packed(link);
		for (auto &one : links)
			if (auto there = one.load(); ((there ^ wanted) & TIE) == 0 && one.compare_exchange_strong(there, 0))
				return;
	}

	void MidiLinks::forget(int target)
	{
		for (const int control : controlsOf(target))
			remove({target, control});
	}

	void MidiLinks::clear()
	{
		for (auto &one : links)
			one.store(0);
	}
}

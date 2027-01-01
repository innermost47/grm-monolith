// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/midi/MidiLinks.h"
#include <algorithm>

namespace instrument
{
	bool MidiLinks::add(MidiLink link)
	{
		if (!link.isSet())
			return false;
		const auto wanted = packed(link);
		if (std::any_of(links.begin(), links.end(), [wanted](const auto &one) { return one.load() == wanted; }))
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

	void MidiLinks::remove(MidiLink link)
	{
		for (auto &one : links)
			if (auto there = packed(link); one.compare_exchange_strong(there, 0))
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

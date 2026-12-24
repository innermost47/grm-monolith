// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/DrawPlan.h"
#include <algorithm>
#include <utility>
#include "core/PlaceConstants.hpp"

namespace instrument
{
	namespace
	{
		auto on(const DrawPlan::Order &some, int track)
		{
			return std::find_if(some.begin(), some.end(), [track](PatternId id) { return id.track == track; });
		}
	}

	DrawPlan::DrawPlan(const SequencerData &sequencer, const Order &asked, const std::function<bool(PatternId)> &canDraw) : data(sequencer)
	{
		auto found = asked; // it grows as it is read: who follows a follower
		for (std::size_t i = 0; i < found.size(); ++i)
			for (int t = 0; t < place::SEATED; ++t)
				if (const PatternId id{found[i].scene, t, found[i].pattern}; data.tracks[static_cast<std::size_t>(t)].draw.follows(found[i].track) && on(found, t) == found.end() && data.together(id) && canDraw(id))
					found.push_back(id);
		if (asked.size() == 1) // what the hand threw comes first, whoever it listens to
		{
			placed[static_cast<std::size_t>(asked.front().track)] = true;
			all.push_back(asked.front());
		}
		for (const auto id : found)
			place(id, found);
	}

	void DrawPlan::place(PatternId id, const Order &found)
	{
		if (std::exchange(placed[static_cast<std::size_t>(id.track)], true))
			return;
		if (const auto other = on(found, data.tracks[static_cast<std::size_t>(id.track)].draw.track.load()); other != found.end())
			place(*other, found);
		all.push_back(id);
	}

	PatternId DrawPlan::heardOn(int track) const
	{
		const auto drawn = on(all, track);
		return drawn != all.end() ? *drawn : data.shown(track);
	}
}

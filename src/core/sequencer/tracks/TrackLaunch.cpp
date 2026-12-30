// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/sequencer/tracks/TrackLaunch.h"

namespace instrument
{
	bool TrackLaunch::isOn(const SequencerData &data, int index, bool rolling, bool itself)
	{
		const auto &track = data.tracks[static_cast<std::size_t>(index)];
		return itself && !rolling ? track.alone.load() : track.requested.load();
	}

	void TrackLaunch::set(SequencerData &data, int index, bool rolling, bool itself, bool on)
	{
		auto &track = data.tracks[static_cast<std::size_t>(index)];
		if (itself && !rolling)
		{
			track.alone.store(on);
			if (!on)
				return;
		}
		track.requested.store(on); // a tanpura that was started goes on when the transport starts
		if (!rolling)
			track.running.store(on);
	}
}

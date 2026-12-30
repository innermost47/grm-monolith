// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/sequencer/tracks/OpenTracks.h"

namespace instrument
{
	unsigned OpenTracks::open() const
	{
		const int now = kept.load();
		return (now & BY_HAND) != 0 ? static_cast<unsigned>(now) & ((1u << tracks) - 1u) : 1u << chosen.load();
	}

	int OpenTracks::count() const
	{
		const unsigned shown = open();
		int found = 0;
		for (int t = 0; t < tracks; ++t)
			found += static_cast<int>(shown >> t & 1u);
		return found;
	}

	void OpenTracks::set(int track, bool toOpen)
	{
		const unsigned bit = 1u << track;
		keep(toOpen ? open() | bit : open() & ~bit);
	}

	void OpenTracks::follow()
	{
		if (count() == 1)
			kept.store(AS_CHOSEN);
	}
}

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/sequencer/SequencerData.h"

namespace instrument
{
	// Play and stop of one track, whoever asks: at the next bar, or at once while the transport is at rest. `itself`: a tanpura that
	// plays by itself, which does so even then. Any thread.
	class TrackLaunch
	{
	public:
		static bool isOn(const SequencerData &data, int track, bool rolling, bool itself);
		static void set(SequencerData &data, int track, bool rolling, bool itself, bool on);
	};
}

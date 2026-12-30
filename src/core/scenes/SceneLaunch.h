// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/sequencer/SequencerData.h"

namespace instrument
{
	// A scene is picked: shown and edited or, in Live, played from the next bar on; picked again meanwhile, it is taken back. Any thread.
	class SceneLaunch
	{
	public:
		static void pick(SequencerData &data, int scene);
	};
}

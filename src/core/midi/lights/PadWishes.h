// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/midi/PadLight.hpp"

class GrmMonolithAudioProcessor;

namespace instrument
{
	// What every linked pad should show: whether the button it presses is on, off, or waits for its bar. The same as the window shows,
	// open or not. Interface thread.
	class PadWishes
	{
	public:
		static std::vector<PadWish> of(GrmMonolithAudioProcessor &processor);

	private:
		static PadLight lightOf(GrmMonolithAudioProcessor &processor, int button);
	};
}

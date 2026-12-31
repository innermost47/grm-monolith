// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/engine/VoiceReadings.h"

namespace instrument
{
	void VoiceReadings::reset()
	{
		for (auto &module : notes)
			for (auto &note : module)
				note.store(0.0f, std::memory_order_relaxed);
	}

	void VoiceReadings::holds(int module, int voice, bool playing, double note)
	{
		notes[module][voice].store(playing ? static_cast<float>(note + 1.0) : 0.0f, std::memory_order_relaxed);
	}

	void VoiceReadings::struck(int module, unsigned which)
	{
		for (int pad = 0; pad < DRUM_PADS; ++pad)
			if ((which >> pad & 1u) != 0)
				pads[module][pad].fetch_add(1u, std::memory_order_relaxed);
	}

	void VoiceReadings::breathes(int module, const BreathReading &now)
	{
		air[module].store(now.air, std::memory_order_relaxed);
		inhales[module].store(now.inhaling, std::memory_order_relaxed);
		blows[module].store(now.blowing, std::memory_order_relaxed);
		endless[module].store(now.endless, std::memory_order_relaxed);
	}

	PadStrokes VoiceReadings::strokes(int module) const
	{
		PadStrokes counts;
		for (std::size_t pad = 0; pad < counts.size(); ++pad)
			counts[pad] = pads[module][pad].load(std::memory_order_relaxed);
		return counts;
	}
}

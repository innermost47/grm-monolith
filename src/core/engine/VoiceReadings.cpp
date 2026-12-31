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

	void VoiceReadings::speaks(int module, const MouthGesture *mouth, const MouthOrder *order)
	{
		static constexpr MouthStroke NONE;
		for (int s = 0; s < SHUTTERS; ++s)
		{
			const auto &stroke = order != nullptr ? order->strokes[static_cast<std::size_t>(s)] : NONE;
			const double now[STROKE] = {stroke.place, stroke.behind, stroke.ahead, stroke.width, stroke.amount};
			for (int i = 0; i < STROKE; ++i)
				narrow[module][s][i].store(static_cast<float>(now[i]), std::memory_order_relaxed);
		}
		if (mouth != nullptr)
		{
			const double now[ORGANS] = {mouth->jaw, mouth->tongue, mouth->height, mouth->lips, mouth->larynx, mouth->velum, mouth->ring};
			for (int i = 0; i < ORGANS; ++i)
				organs[module][i].store(static_cast<float>(now[i]), std::memory_order_relaxed);
		}
		speaking[module].store(mouth != nullptr, std::memory_order_relaxed);
	}

	MouthReading VoiceReadings::mouth(int module) const
	{
		const auto at = [&](int organ) { return static_cast<double>(organs[module][organ].load(std::memory_order_relaxed)); };
		MouthReading now{{at(0), at(1), at(2), at(3), at(4), at(5), at(6)}, speaking[module].load(std::memory_order_relaxed)};
		for (int s = 0; s < SHUTTERS; ++s)
		{
			const auto part = [&](int i) { return static_cast<double>(narrow[module][s][i].load(std::memory_order_relaxed)); };
			now.strokes[static_cast<std::size_t>(s)] = {part(0), part(1), part(2), part(3), part(4)};
		}
		return now;
	}

	PadStrokes VoiceReadings::strokes(int module) const
	{
		PadStrokes counts;
		for (std::size_t pad = 0; pad < counts.size(); ++pad)
			counts[pad] = pads[module][pad].load(std::memory_order_relaxed);
		return counts;
	}
}

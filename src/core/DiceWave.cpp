// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/DiceWave.h"
#include <algorithm>
#include <cmath>
#include "core/DiceConstants.hpp"
#include "core/ParameterRegistry.h"
#include "core/PlaceConstants.hpp"

namespace instrument
{
	namespace
	{
		double eased(double share) { return share * share * (3.0 - 2.0 * share); }
	}

	void DiceWave::meet(unsigned tracks)
	{
		unsigned riding = 0;
		for (int t = 0; t < place::SEATED; ++t)
		{
			if (!rides(t))
				themes[static_cast<std::size_t>(t)] = NEVER; // it will join from what it has then
			else
				riding |= tracks & 1u << t;
		}
		if ((riding & drawn) != 0)
			turn();
	}

	void DiceWave::turn()
	{
		if (drawn == 0)
			return;
		drawn = 0;
		phase += 1.0 / std::max(1.0, std::round(setting(dice::WAVE_ID)));
		if (phase < 1.0 - 1e-6)
			return;
		phase = 0.0;
		++waves;
	}

	void DiceWave::rest()
	{
		phase = 0.0;
		waves = 0;
		drawn = 0;
		themes.fill(NEVER);
	}

	double DiceWave::level() const
	{
		return phase < dice::CREST ? eased(phase / dice::CREST) : phase < dice::REST ? 1.0 - eased((phase - dice::CREST) / (dice::REST - dice::CREST)) : 0.0;
	}

	double DiceWave::intensity(int track) const
	{
		const juce::String prefix(ParameterRegistry::modulePrefix(track));
		const double knob = setting(prefix + dice::INTENSITY_ID);
		if (!rides(track))
			return knob;
		const double low = std::min(knob, setting(prefix + dice::FLOOR_ID));
		return low + (knob - low) * level() * dice::PEAKS[static_cast<std::size_t>(waves) % std::size(dice::PEAKS)];
	}

	DiceThrow DiceWave::of(int track) const
	{
		const int theme = themes[static_cast<std::size_t>(track)];
		return {intensity(track), goesAlong(track) && (theme == NEVER || theme == waves)};
	}

	void DiceWave::thrown(int track)
	{
		if (!goesAlong(track))
			return;
		themes[static_cast<std::size_t>(track)] = waves;
		drawn |= 1u << track;
	}
}

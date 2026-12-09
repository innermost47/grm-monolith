// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/PatternSoundSync.h"
#include "core/ParameterRegistry.h"

namespace instrument
{
	PatternSoundSync::PatternSoundSync(SequencerData &sequencer, Live liveParameters)
		: data(sequencer), live(std::move(liveParameters)) {}

	PatternSound PatternSoundSync::liveSound() const
	{
		PatternSound sound;
		const auto count = ParameterRegistry::definitions().size();
		sound.values.resize(count);
		for (std::size_t i = 0; i < count; ++i)
			sound.values[i] = live.parameters->valueAt(i);
		sound.preset = live.presetName();
		return sound;
	}

	void PatternSoundSync::keepLiveSound()
	{
		if (active >= 0 && (data.isEdited(active) || data.sounds.has(active)))
			data.sounds.set(active, liveSound());
	}

	void PatternSoundSync::update(int activePattern)
	{
		const int heard = data.soundPattern.load();
		const bool switched = activePattern != active || heard != lastHeard;
		if (activePattern != active)
		{
			keepLiveSound(); // what was tweaked since the last call stays with the pattern left
			active = activePattern;
			if (const auto sound = data.sounds.get(active))
			{
				live.write(sound->values);
				live.showPreset(sound->preset);
			}
		}
		// Once the parameters hold the new sound (or the audio switched sounds on its own), the models solved from
		// them are current again.
		if (switched)
		{
			lastHeard = heard;
			data.soundGeneration.fetch_add(1);
		}
		keepLiveSound();
	}
}

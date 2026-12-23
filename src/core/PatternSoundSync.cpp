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
		sound.dirty = live.presetDirty();
		sound.names = live.names();
		sound.rests = live.rests();
		return sound;
	}

	void PatternSoundSync::keepLiveSound()
	{
		if (selected >= 0 && (data.isEdited(selected) || data.sounds.has(selected)))
			data.sounds.set(selected, liveSound());
	}

	void PatternSoundSync::restoreSession(const std::optional<juce::String> &preset, bool dirty)
	{
		selected = data.editedPattern.load();
		lastHeard = data.soundPattern.load();
		if (preset)
			live.showPreset(*preset, dirty);
		else if (const auto sound = data.sounds.get(selected))
			live.showPreset(sound->preset, sound->dirty);
		else
			live.showPreset({}, false);
		data.soundGeneration.fetch_add(1);
	}

	void PatternSoundSync::update(int selectedPattern)
	{
		const int heard = data.soundPattern.load();
		const bool switched = selectedPattern != selected || heard != lastHeard;
		if (selectedPattern != selected)
		{
			keepLiveSound(); // what was tweaked since the last call stays with the pattern left
			selected = selectedPattern;
			if (const auto sound = data.sounds.get(selected))
			{
				live.write(*sound);
				live.showPreset(sound->preset, sound->dirty);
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

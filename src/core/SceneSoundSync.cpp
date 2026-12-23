// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/SceneSoundSync.h"
#include "core/ParameterRegistry.h"

namespace instrument
{
	SceneSoundSync::SceneSoundSync(SequencerData &sequencer, Live liveParameters)
		: data(sequencer), live(std::move(liveParameters)) {}

	SceneSound SceneSoundSync::liveSound() const
	{
		SceneSound sound;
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

	void SceneSoundSync::keepLiveSound()
	{
		if (selected >= 0 && (data.isEdited(selected) || data.sounds.has(selected)))
			data.sounds.set(selected, liveSound());
	}

	void SceneSoundSync::restoreSession(const std::optional<juce::String> &preset, bool dirty)
	{
		selected = data.editedScene.load();
		lastHeard = data.soundScene.load();
		if (preset)
			live.showPreset(*preset, dirty);
		else if (const auto sound = data.sounds.get(selected))
			live.showPreset(sound->preset, sound->dirty);
		else
			live.showPreset({}, false);
		data.soundGeneration.fetch_add(1);
	}

	void SceneSoundSync::update(int selectedScene)
	{
		const int heard = data.soundScene.load();
		const bool switched = selectedScene != selected || heard != lastHeard;
		if (selectedScene != selected)
		{
			keepLiveSound(); // what was tweaked since the last call stays with the scene left
			selected = selectedScene;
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

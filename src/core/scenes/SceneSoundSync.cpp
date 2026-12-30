// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/scenes/SceneSoundSync.h"
#include <algorithm>
#include <utility>
#include "core/modules/ParameterRegistry.h"
#include "core/modules/InstrumentKnobs.h"
#include "core/sequencer/PatternInstruments.h"

namespace instrument
{
	SceneSoundSync::SceneSoundSync(SequencerData &sequencer, Live liveParameters)
		: data(sequencer), live(std::move(liveParameters)) {}

	SceneSound SceneSoundSync::liveSound() const
	{
		SceneSound sound;
		if (auto kept = data.sounds.get(selected))
		{
			PatternInstruments::show(*kept, played);
			sound.instruments = std::move(kept->instruments);
		}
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
		if (selected < 0 || (!isKept(selected) && std::none_of(displayed.begin(), displayed.end(), [](PatternId id) { return id.pattern > 0; })))
			return;
		auto sound = liveSound();
		// MIDI and host automation can change parameters without an editor gesture.
		if (auto previous = data.sounds.get(selected))
		{
			PatternInstruments::show(*previous, played);
			const auto changed = InstrumentKnobs::changed(*previous, sound);
			for (int m = 0; m < NUM_MODULES; ++m)
				if (const auto id = displayed[static_cast<std::size_t>(m)]; id.scene == selected && (changed >> m & 1u))
					PatternInstruments::choose(sound, *previous, m, id.pattern, written(data, selected, m));
			played = PatternInstruments::shown(sound);
			data.knobs.hold(selected, played);
		}
		data.sounds.set(selected, sound);
	}

	SequencerData::ScenePatterns SceneSoundSync::patternsOf(int scene) const
	{
		auto patterns = data.chosenIn(scene);
		for (auto &id : patterns)
			if (const auto shown = data.shown(id.track); shown.scene == scene) // or its scene is not the one in the window
				id = shown;
		return patterns;
	}

	unsigned SceneSoundSync::written(const SequencerData &data, int scene, int track)
	{
		unsigned patterns = 0;
		for (int p = 0; p < SEQ_PATTERNS; ++p)
			patterns |= (data.isEdited(PatternId{scene, track, p}) || data.hasSettings({scene, track, p})) ? 1u << p : 0u;
		return patterns;
	}

	// A blank pattern opens with the instrument of the one its track comes from, as it does in its roll (RollLender).
	void SceneSoundSync::lend(int scene)
	{
		for (int t = 0; t < NUM_MODULES; ++t)
		{
			const auto id = data.chosen(scene, t), from = std::exchange(seen[static_cast<std::size_t>(t)], id);
			if (from.valid() && from.scene == scene && from != id && !data.isEdited(id) && !data.hasSettings(id))
			{
				// Replacing a pending launch borrows from the pattern still playing.
				const auto parent = displayed[static_cast<std::size_t>(t)];
				data.sounds.lend(id, data.sounds.instrumentOf(parent.scene == scene ? parent : from));
			}
		}
	}

	void SceneSoundSync::restoreSession(const std::optional<juce::String> &preset, bool dirty)
	{
		selected = data.editedScene.load();
		displayed = seen = data.chosenIn(selected);
		const auto kept = data.sounds.get(selected);
		played = kept ? PatternInstruments::shown(*kept) : Lineup{}; // what was in the knobs when it was saved
		data.knobs.hold(selected, played);
		lastHeard = data.soundScene.load();
		if (preset)
			live.showPreset(*preset, dirty);
		else if (kept)
			live.showPreset(kept->preset, kept->dirty);
		else
			live.showPreset({}, false);
		data.soundGeneration.fetch_add(1);
	}

	void SceneSoundSync::recall(int selectedScene)
	{
		selected = -1;
		if (selectedScene >= 0)
			seen = data.chosenIn(selectedScene);
		update(selectedScene);
	}

	void SceneSoundSync::update(int selectedScene)
	{
		keepLiveSound();
		if (selectedScene >= 0)
			lend(selectedScene);
		displayed = selectedScene >= 0 ? patternsOf(selectedScene) : SequencerData::ScenePatterns{};
		const int heard = data.soundScene.load();
		const auto wanted = selectedScene >= 0 ? data.sounds.lineup(displayed) : Lineup{};
		const bool moved = selectedScene != selected || wanted != played;
		const bool switched = moved || heard != lastHeard;
		if (moved)
		{
			selected = selectedScene;
			played = wanted;
			const KnobsHold::Writing writing(data.knobs);
			if (auto sound = data.sounds.get(selected))
			{
				PatternInstruments::show(*sound, wanted);
				data.sounds.place(selected, *sound);
				live.write(*sound);
				live.showPreset(sound->preset, sound->dirty);
			}
			data.knobs.hold(selected, played);
		}
		// Once the parameters hold the new sound (or the audio switched sounds on its own), the models solved from
		// them are current again.
		if (switched)
		{
			lastHeard = heard;
			data.soundGeneration.fetch_add(1);
		}
		if (selected >= 0 && !data.sounds.has(selected))
			keepLiveSound();
	}

	void SceneSoundSync::hold(const SceneSound &sound)
	{
		if (selected < 0)
			return;
		if (isKept(selected) || !PatternInstruments::isPlain(sound))
			data.sounds.place(selected, sound);
		seen = data.chosenIn(selected);
		displayed = patternsOf(selected);
		played = PatternInstruments::shown(sound);
		data.knobs.hold(selected, played);
	}

	void SceneSoundSync::align(SceneSound &sound) const
	{
		if (selected < 0)
			return;
		auto lineup = PatternInstruments::shown(sound);
		for (const auto &id : patternsOf(selected))
			if (id.track < NUM_MODULES)
				lineup.of[static_cast<std::size_t>(id.track)] = static_cast<std::uint8_t>(sound.instruments[static_cast<std::size_t>(id.track)].number(id.pattern));
		PatternInstruments::show(sound, lineup);
	}

	void SceneSoundSync::loaded()
	{
		if (selected < 0)
			return;
		auto sound = liveSound();
		PatternInstruments::Written shown{};
		if (isKept(selected))
			for (const auto &id : patternsOf(selected))
				if (id.track < NUM_MODULES)
					shown[static_cast<std::size_t>(id.track)] = static_cast<std::uint8_t>(1u << id.pattern);
		PatternInstruments::gather(sound, shown);
		hold(sound);
	}

	std::optional<SceneSound> SceneSoundSync::soundOf(int scene) const
	{
		return scene == selected && scene >= 0 ? std::make_optional(liveSound()) : data.sounds.get(scene);
	}

	std::optional<PatternInstrument> SceneSoundSync::instrumentOf(PatternId id) const
	{
		if (!id.valid() || id.track >= NUM_MODULES)
			return std::nullopt;
		const auto sound = soundOf(id.scene);
		const int number = data.sounds.instrumentOf(id);
		auto part = sound ? PatternInstruments::find(*sound, id.track, number) : std::nullopt;
		return part ? std::make_optional(PatternInstrument{id, number, std::move(*part)}) : std::nullopt;
	}

	void SceneSoundSync::change(int scene, const SceneSound &sound)
	{
		data.sounds.place(scene, sound);
		if (scene == selected)
			recall(scene);
	}

	void SceneSoundSync::bring(PatternId id, const PatternInstrument &instrument)
	{
		if (!id.valid() || id.track >= NUM_MODULES || id.track != instrument.from.track)
			return;
		if (auto sound = soundOf(id.scene))
		{
			PatternInstruments::bring(*sound, id.track, id.pattern, instrument.part, written(data, id.scene, id.track));
			change(id.scene, *sound);
		}
	}

	void SceneSoundSync::spread(PatternId id)
	{
		if (!id.valid() || id.track >= NUM_MODULES)
			return;
		if (auto sound = soundOf(id.scene))
		{
			PatternInstruments::spread(*sound, id.track, id.pattern);
			change(id.scene, *sound);
		}
	}
}

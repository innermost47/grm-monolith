// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/EditHistory.h"
#include "PluginProcessor.h"
#include "core/ParameterRegistry.h"
#include "core/SceneBank.h"
#include <algorithm>

namespace instrument
{
	EditHistory::EditHistory(GrmMonolithAudioProcessor &owner)
		: processor(owner), previousMappings(mappings()), starts(ParameterRegistry::definitions().size())
	{
		for (auto *param : processor.getParameters())
			param->addListener(this);
	}

	EditHistory::~EditHistory()
	{
		for (auto *param : processor.getParameters())
			param->removeListener(this);
	}

	void EditHistory::checkSession()
	{
		if (!resetRequested.exchange(false))
			return;
		actions.clear();
		cursor = 0;
		sequence.reset();
		sound.reset();
		savedSounds.clear();
		for (auto &start : starts)
			start.reset();
		previousMappings = mappings();
	}

	void EditHistory::record(Action action)
	{
		actions.resize(cursor);
		if (actions.size() == EDIT_HISTORY_LIMIT)
			actions.pop_front();
		actions.push_back(std::move(action));
		cursor = actions.size();
	}

	bool EditHistory::move(bool redo)
	{
		captureMappings();
		if (sequence || sound || applying || std::any_of(starts.begin(), starts.end(), [](const auto &s) { return s.has_value(); }))
			return false;
		if (redo ? cursor == actions.size() : cursor == 0)
			return false;
		const juce::ScopedValueSetter<bool> guard(applying, true);
		actions[redo ? cursor++ : --cursor](redo);
		processor.syncSceneSound();
		processor.rollLender().forget(); // what comes back is as it was, blank or not
		return true;
	}

	EditHistory::Mappings EditHistory::mappings() const
	{
		Mappings result(static_cast<size_t>(processor.getMidiLearnManager().count()));
		for (size_t n = 0; n < result.size(); ++n)
			result[n] = processor.getMidiLearnManager().getMappedCC(static_cast<int>(n));
		return result;
	}

	void EditHistory::captureMappings()
	{
		checkSession();
		if (applying)
			return;
		auto current = mappings();
		if (current == previousMappings)
			return;
		record([this, before = previousMappings, after = current](bool redo)
		{
			auto &learn = processor.getMidiLearnManager();
			learn.cancelLearn();
			previousMappings = redo ? after : before;
			for (size_t n = 0; n < previousMappings.size(); ++n)
				learn.setMappedCC(static_cast<int>(n), previousMappings[n]);
		});
		previousMappings = std::move(current);
	}

	void EditHistory::select(int scene)
	{
		processor.getSequencerData().selectScene(scene);
		processor.syncSceneSound();
	}

	void EditHistory::saved()
	{
		checkSession();
		auto current = processor.currentSound();
		savedSounds.insert_or_assign(current.preset, std::move(current));
	}

	void EditHistory::applySound(const SceneSound &state, int only)
	{
		const auto &defs = ParameterRegistry::definitions();
		auto &presets = processor.getPresetManager();
		for (size_t i = 0; i < defs.size(); ++i)
		{
			if (only >= 0 ? i != static_cast<size_t>(only) : defs[i].session)
				continue;
			auto *param = processor.getAPVTS().getParameter(defs[i].id);
			const float value = param->convertTo0to1(state.values[i]);
			if (juce::approximatelyEqual(param->getValue(), value))
				continue;
			param->beginChangeGesture();
			param->setValueNotifyingHost(value);
			param->endChangeGesture();
		}
		if (only >= 0 && defs[static_cast<size_t>(only)].session)
			return;
		if (only < 0)
		{
			processor.instrumentNames().set(state.names);
			processor.knobRests().set(state.rests);
			presets.showLoaded(state.preset);
		}
		// Undo across a save must compare against what is now on disk. Never rewrite a preset file here.
		const auto now = processor.currentSound();
		const auto saved = savedSounds.find(now.preset);
		const auto &reference = saved != savedSounds.end() ? saved->second : state;
		bool dirty = reference.dirty || reference.preset != now.preset || !(reference.names == now.names);
		for (size_t i = 0; i < defs.size(); ++i)
			if (!defs[i].session && !juce::approximatelyEqual(reference.values[i], now.values[i]))
				dirty = true;
		presets.restoreDirty(dirty);
	}

	void EditHistory::parameterGestureChanged(int index, bool starting)
	{
		auto *manager = juce::MessageManager::getInstanceWithoutCreating();
		if (!manager || !manager->isThisTheMessageThread() || applying || sound)
			return;
		checkSession();
		const auto i = static_cast<size_t>(index);
		auto &start = starts[i];
		if (starting)
		{
			captureMappings();
			start = processor.currentSound();
			return;
		}
		if (!start)
			return;
		auto before = std::move(*start);
		start.reset();
		auto after = processor.currentSound();
		if (before.values[i] == after.values[i])
			return;
		const int scene = processor.getSequencerData().editedScene.load();
		record([this, before = std::move(before), after = std::move(after), index, scene](bool redo)
		{
			if (!ParameterRegistry::definitions()[static_cast<size_t>(index)].session)
				select(scene);
			applySound(redo ? after : before, index);
		});
	}

	void EditHistory::choosePreset(int program)
	{
		changeSound([this, program] { processor.getPresetManager().loadProgram(program); });
	}

	void EditHistory::changeSound(const std::function<void()> &change)
	{
		beginSound();
		change();
		endSound();
	}

	void EditHistory::beginSound()
	{
		captureMappings();
		processor.syncSceneSound();
		sound.emplace(processor.getSequencerData().editedScene.load(), processor.currentSound());
	}

	void EditHistory::endSound()
	{
		checkSession();
		if (!sound)
			return;
		auto [scene, before] = std::move(*sound);
		sound.reset();
		auto after = processor.currentSound();
		if (before == after)
			return;
		record([this, scene = scene, before = std::move(before), after = std::move(after)](bool redo)
		{
			select(scene);
			applySound(redo ? after : before);
		});
		processor.syncSceneSound();
	}

	SequenceEdit EditHistory::grid(int scene) const
	{
		auto &data = processor.getSequencerData();
		SequenceEdit state;
		state.target = scene;
		state.selected = data.editedScene.load();
		state.scene = SceneBank::copy(data, scene);
		state.live = data.liveMode.load();
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			state.mute[t] = data.tracks[t].mute.load();
			state.solo[t] = data.tracks[t].solo.load();
		}
		return state;
	}

	void EditHistory::beginSequence(int scene)
	{
		captureMappings();
		processor.syncSceneSound();
		wholeScene = scene >= 0;
		hold.reset(); // a hand that was never seen leaving
		if (!wholeScene)
			hold.emplace(processor.getSequencerData());
		sequence = grid(wholeScene ? scene : processor.getSequencerData().editedScene.load());
	}

	void EditHistory::endSequence()
	{
		hold.reset();
		checkSession();
		if (!sequence)
			return;
		auto before = std::move(*sequence);
		sequence.reset();
		auto after = grid(before.target);
		if (wholeScene && after.target == after.selected)
			processor.recallSceneSound();
		if (before.scene.sameMusic(after.scene) && before.live == after.live && before.scene.timing == after.scene.timing &&
			before.mute == after.mute && before.solo == after.solo &&
			(!wholeScene || (before.scene.sound == after.scene.sound && before.selected == after.selected)))
			return;
		record([this, before = std::move(before), after = std::move(after), whole = wholeScene](bool redo)
		{
			restoreGrid(redo ? after : before, redo ? before : after, whole);
		});
	}

	void EditHistory::restoreGrid(const SequenceEdit &target, const SequenceEdit &source, bool whole)
	{
		auto &data = processor.getSequencerData();
		if (target.live != source.live)
		{
			data.liveMode.store(target.live);
			if (!target.live)
			{
				data.livePendingScene.store(-1);
				data.requestedSound.store(data.soundScene.load());
			}
		}
		if (!(target.scene.timing == source.scene.timing))
			data.scenes[target.target].timing.store(target.scene.timing);
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			if (target.mute[t] != source.mute[t])
				data.tracks[t].mute.store(target.mute[t]);
			if (target.solo[t] != source.solo[t])
				data.tracks[t].solo.store(target.solo[t]);
		}
		if (whole)
		{
			select(target.selected);
			SceneBank::paste(data, target.target, target.scene);
			if (target.target == target.selected)
				processor.recallSceneSound();
		}
		else if (!target.scene.sameMusic(source.scene))
		{
			select(target.target);
			SceneBank::pasteMusic(data, target.target, target.scene, source.scene);
		}
	}
}

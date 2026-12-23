// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/EditHistory.h"
#include "PluginProcessor.h"
#include "core/ParameterRegistry.h"
#include "core/PatternBank.h"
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
		processor.syncPatternSound();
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

	void EditHistory::select(int pattern)
	{
		processor.getSequencerData().selectPattern(pattern);
		processor.syncPatternSound();
	}

	void EditHistory::saved()
	{
		checkSession();
		auto current = processor.currentSound();
		savedSounds.insert_or_assign(current.preset, std::move(current));
	}

	void EditHistory::applySound(const PatternSound &state, int only)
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
		const int pattern = processor.getSequencerData().editedPattern.load();
		record([this, before = std::move(before), after = std::move(after), index, pattern](bool redo)
		{
			if (!ParameterRegistry::definitions()[static_cast<size_t>(index)].session)
				select(pattern);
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
		processor.syncPatternSound();
		sound.emplace(processor.getSequencerData().editedPattern.load(), processor.currentSound());
	}

	void EditHistory::endSound()
	{
		checkSession();
		if (!sound)
			return;
		auto [pattern, before] = std::move(*sound);
		sound.reset();
		auto after = processor.currentSound();
		if (before == after)
			return;
		record([this, pattern = pattern, before = std::move(before), after = std::move(after)](bool redo)
		{
			select(pattern);
			applySound(redo ? after : before);
		});
		processor.syncPatternSound();
	}

	SequenceEdit EditHistory::grid(int pattern) const
	{
		auto &data = processor.getSequencerData();
		SequenceEdit state;
		state.target = pattern;
		state.selected = data.editedPattern.load();
		state.pattern = PatternBank::copy(data, pattern);
		state.live = data.liveMode.load();
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			state.mute[t] = data.tracks[t].mute.load();
			state.solo[t] = data.tracks[t].solo.load();
		}
		return state;
	}

	void EditHistory::beginSequence(int pattern)
	{
		captureMappings();
		processor.syncPatternSound();
		wholePattern = pattern >= 0;
		sequence = grid(wholePattern ? pattern : processor.getSequencerData().editedPattern.load());
	}

	void EditHistory::endSequence()
	{
		checkSession();
		if (!sequence)
			return;
		auto before = std::move(*sequence);
		sequence.reset();
		auto after = grid(before.target);
		if (wholePattern && after.target == after.selected)
			processor.recallPatternSound();
		if (before.pattern.sameMusic(after.pattern) && before.live == after.live && before.pattern.timing == after.pattern.timing &&
			before.mute == after.mute && before.solo == after.solo &&
			(!wholePattern || (before.pattern.sound == after.pattern.sound && before.selected == after.selected)))
			return;
		record([this, before = std::move(before), after = std::move(after), whole = wholePattern](bool redo)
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
				data.livePendingPattern.store(-1);
				data.requestedSound.store(data.soundPattern.load());
			}
		}
		if (!(target.pattern.timing == source.pattern.timing))
			data.patterns[target.target].timing.store(target.pattern.timing);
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
			PatternBank::paste(data, target.target, target.pattern);
			if (target.target == target.selected)
				processor.recallPatternSound();
		}
		else if (!target.pattern.sameMusic(source.pattern))
		{
			select(target.target);
			PatternBank::pasteSteps(data, target.target, target.pattern);
		}
	}
}

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/sequencer/EditHistory.h"
#include "PluginProcessor.h"
#include "core/modules/InstrumentKnobs.h"
#include "core/modules/ParameterRegistry.h"
#include "core/sequencer/PatternInstruments.h"
#include "core/modules/PlayerLinks.h"
#include "core/modules/SungKeys.h"
#include "core/modules/KeptPlaces.h"
#include "core/scenes/SceneBank.h"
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
		lastSeries = 0;
		savedSounds.clear();
		for (auto &start : starts)
			start.reset();
		previousMappings = mappings();
	}

	void EditHistory::record(Action action)
	{
		lastSeries = 0;
		if (gathered != nullptr)
			return gathered->push_back(std::move(action));
		actions.resize(cursor);
		if (actions.size() == EDIT_HISTORY_LIMIT)
			actions.pop_front();
		actions.push_back(std::move(action));
		cursor = actions.size();
	}

	void EditHistory::changeKey(int root, int scale)
	{
		checkSession();
		auto &data = processor.getSequencerData();
		const int beforeRoot = data.keyRoot.load(), beforeScale = data.keyScale.load();
		if (root == beforeRoot && scale == beforeScale)
			return;
		data.setKey(root, scale);
		++revision;
		record([this, beforeRoot, beforeScale, root, scale](bool redo)
		{
			processor.getSequencerData().setKey(redo ? root : beforeRoot, redo ? scale : beforeScale);
			++revision;
		});
	}

	bool EditHistory::isBusy() const
	{
		return sequence || sound || applying || std::any_of(starts.begin(), starts.end(), [](const auto &s) { return s.has_value(); });
	}

	bool EditHistory::move(bool redo)
	{
		processor.take().finish(); // what is being recorded is the last thing that was done
		captureMappings();
		if (isBusy())
			return false;
		lastSeries = 0;
		processor.dicePads().stopAll();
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
		const auto &learn = processor.getMidiLearnManager();
		return {learn.mappings(), learn.buttons().all()};
	}

	void EditHistory::captureMappings()
	{
		checkSession();
		if (applying || mappingsHeld)
			return;
		auto current = mappings();
		if (current == previousMappings)
			return;
		record([this, before = previousMappings, after = current](bool redo)
		{
			auto &learn = processor.getMidiLearnManager();
			learn.cancelLearn();
			previousMappings = redo ? after : before;
			learn.setMappings(previousMappings.knobs);
			learn.buttons().set(previousMappings.buttons);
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

	EditHistory::Start EditHistory::start(std::optional<int> held) const
	{
		const auto &data = processor.getSequencerData();
		Start start{data.editedScene.load(), processor.currentSound(), {}, held ? std::make_unique<PatternHold>(data, *held) : nullptr};
		for (int t = 0; t < SEQ_TRACKS; ++t)
			start.shown[static_cast<size_t>(t)] = data.shown(t);
		return start;
	}

	void EditHistory::pick(const Start &before, SceneSound &after, unsigned modules)
	{
		if (modules == 0)
			return;
		for (int m = 0; m < NUM_MODULES; ++m)
			if (const auto shown = before.shown[static_cast<size_t>(m)]; (modules >> m & 1u) != 0 && shown.scene == before.scene)
				PatternInstruments::choose(after, before.sound, m, shown.pattern, SceneSoundSync::written(processor.getSequencerData(), before.scene, m));
		processor.holdSound(after);
	}

	void EditHistory::write(std::size_t index, float value)
	{
		auto *param = processor.getAPVTS().getParameter(ParameterRegistry::definitions()[index].id);
		const float place = param->convertTo0to1(value);
		if (juce::approximatelyEqual(param->getValue(), place))
			return;
		param->beginChangeGesture();
		param->setValueNotifyingHost(place);
		param->endChangeGesture();
	}

	void EditHistory::wear(SceneSound state)
	{
		const auto &defs = ParameterRegistry::definitions();
		processor.alignSound(state);
		const KnobsHold::Writing writing(processor.getSequencerData().knobs);
		for (size_t i = 0; i < defs.size(); ++i)
			if (!defs[i].session || InstrumentKnobs::moduleOf(i) >= 0)
				write(i, state.values[i]);
		processor.instrumentNames().set(state.names);
		processor.knobRests().set(state.rests);
		processor.getPresetManager().showLoaded(state.preset);
		tellDirty(state);
		state.dirty = processor.getPresetManager().isDirty();
		processor.holdSound(state);
	}

	void EditHistory::tellDirty(const SceneSound &state)
	{
		// Undo across a save must compare against what is now on disk. Never rewrite a preset file here.
		const auto &defs = ParameterRegistry::definitions();
		const auto now = processor.currentSound();
		const auto saved = savedSounds.find(now.preset);
		const auto &reference = saved != savedSounds.end() ? saved->second : state;
		bool dirty = reference.dirty || reference.preset != now.preset || !(reference.names == now.names);
		for (size_t i = 0; i < defs.size(); ++i)
			if (!defs[i].session && !juce::approximatelyEqual(reference.values[i], now.values[i]))
				dirty = true;
		processor.getPresetManager().restoreDirty(dirty);
	}

	void EditHistory::lookAt(const SceneSound &state, PatternId shown)
	{
		auto &data = processor.getSequencerData();
		if (!shown.valid() || shown.track >= NUM_MODULES)
			return;
		const auto &all = state.instruments[static_cast<size_t>(shown.track)];
		if (all.number(data.shown(shown.track).pattern) != all.shown)
			data.show(shown);
	}

	void EditHistory::bringBack(const SceneSound &state, PatternId shown)
	{
		auto sound = processor.currentSound();
		PatternInstruments::restore(sound, state, shown.track);
		sound.dirty = state.dirty;
		lookAt(state, shown);
		wear(std::move(sound));
	}

	void EditHistory::turn(const SceneSound &state, int index, PatternId shown)
	{
		const auto place = static_cast<size_t>(index);
		const int module = InstrumentKnobs::moduleOf(place);
		auto sound = processor.currentSound();
		const int number = module >= 0 ? state.instruments[static_cast<size_t>(module)].shown : 0;
		if (module < 0 || sound.instruments[static_cast<size_t>(module)].shown == number)
		{
			write(place, state.values[place]);
			if (!ParameterRegistry::definitions()[place].session)
				tellDirty(state);
			return;
		}
		// Another pattern of this track is in sight, with another instrument: it is that one that turned.
		PatternInstruments::turn(sound, module, number, place, state.values[place]);
		lookAt(state, shown);
		wear(std::move(sound));
	}

	void EditHistory::parameterGestureChanged(int index, bool starting)
	{
		auto *manager = juce::MessageManager::getInstanceWithoutCreating();
		if (!manager || !manager->isThisTheMessageThread() || applying || sound)
			return;
		checkSession();
		const auto i = static_cast<size_t>(index);
		const int module = InstrumentKnobs::moduleOf(i);
		if (starting)
		{
			captureMappings();
			starts[i] = start(module >= 0 ? std::make_optional(module) : std::nullopt);
			return;
		}
		if (!starts[i])
			return;
		auto before = std::move(*starts[i]);
		starts[i].reset();
		auto after = processor.currentSound();
		if (before.sound.values[i] == after.values[i])
			return;
		const auto shown = module >= 0 ? before.shown[static_cast<size_t>(module)] : PatternId{};
		bool picked = false;
		if (module >= 0)
		{
			pick(before, after, 1u << module);
			// A new assignment needs the whole part on undo. Otherwise restore only this
			// knob, leaving any concurrent host changes on the same module untouched.
			const auto m = static_cast<std::size_t>(module);
			picked = !(before.sound.instruments[m] == after.instruments[m]) ||
					 (InstrumentKnobs::picked(before.sound.values, after.values) & (1u << module)) != 0;
		}
		record([this, before = std::move(before.sound), after = std::move(after), index, scene = before.scene, shown, picked](bool redo)
		{
			if (shown.valid() || !ParameterRegistry::definitions()[static_cast<size_t>(index)].session)
				select(scene);
			if (picked)
				bringBack(redo ? after : before, shown);
			else
				turn(redo ? after : before, index, shown);
		});
	}

	void EditHistory::choosePreset(int program)
	{
		changeSoundAndRolls([this, program]
		{
			changeWholeSound([this, program]
			{
				const PlayerLinks players(processor.getAPVTS());
				const SungKeys keys(processor.getAPVTS(), processor.knobRests(), processor.viewState());
				const KeptPlaces places(processor.getAPVTS(), processor.knobRests());
				processor.getPresetManager().loadProgram(program);
				players.settleAnew();
				const bool asSaved = processor.getPresetManager().isUserPreset(); // what the artist has saved comes back whole
				keys.settle(!asSaved);
				if (program > 0 && !asSaved) // the first one is to begin anew
					places.restore();
			});
		});
	}

	void EditHistory::asOne(const std::function<void()> &changes)
	{
		if (gathered != nullptr)
			return changes();
		std::vector<Action> all;
		{
			const juce::ScopedValueSetter<std::vector<Action> *> guard(gathered, &all);
			changes();
		}
		if (all.empty())
			return;
		record([all = std::move(all)](bool redo)
		{
			if (redo)
				std::for_each(all.begin(), all.end(), [](const Action &one) { one(true); });
			else
				std::for_each(all.rbegin(), all.rend(), [](const Action &one) { one(false); });
		});
	}

	void EditHistory::changeSoundAndRolls(const std::function<void()> &change)
	{
		asOne([&]
		{
			auto &data = processor.getSequencerData();
			std::array<PatternId, NUM_MODULES> shown;
			const auto phrases = [&]
			{
				std::array<PhraseBank::Shared, NUM_MODULES> now;
				for (std::size_t m = 0; m < now.size(); ++m)
					now[m] = data.phrases.get(shown[m]);
				return now;
			};
			beginSequence();
			for (std::size_t m = 0; m < shown.size(); ++m)
				shown[m] = data.shown(static_cast<int>(m));
			const auto before = phrases();
			change();
			endSequence();
			const auto after = phrases();
			if (before == after)
				return;
			++revision;
			// A roll that is only lent is no music: the sequence does not remember it.
			record([this, shown, before, after](bool redo)
			{
				for (std::size_t m = 0; m < shown.size(); ++m)
					if (before[m] != after[m])
						processor.getSequencerData().phrases.restore(shown[m], redo ? after[m] : before[m]);
				++revision;
			});
		});
	}

	void EditHistory::changeSound(const std::function<void()> &change, unsigned picked)
	{
		beginSound();
		const KnobsHold::Writing writing(processor.getSequencerData().knobs);
		change();
		close(picked, false);
	}

	void EditHistory::changeWholeSound(const std::function<void()> &change)
	{
		beginSound();
		const KnobsHold::Writing writing(processor.getSequencerData().knobs);
		change();
		close(0, true);
	}

	void EditHistory::beginSound()
	{
		captureMappings();
		processor.syncSceneSound();
		sound.emplace(start(PatternHold::EVERY_TRACK));
	}

	void EditHistory::endSound() { close(0, false); }

	void EditHistory::close(unsigned picked, bool whole)
	{
		checkSession();
		if (!sound)
			return;
		if (!whole)
			PlayerLinks(processor.getAPVTS()).settle(sound->sound.values);
		auto before = std::move(*sound);
		sound.reset();
		auto after = processor.currentSound();
		if (before.sound == after)
			return;
		if (!whole)
			pick(before, after, picked | InstrumentKnobs::changed(before.sound, after));
		record([this, before = std::move(before.sound), after = std::move(after), scene = before.scene, shown = before.shown](bool redo)
		{
			select(scene);
			const auto &state = redo ? after : before;
			for (int m = 0; m < NUM_MODULES; ++m)
				if (const auto i = static_cast<size_t>(m); !(before.instruments[i] == after.instruments[i]) || !(PatternInstruments::take(before, m) == PatternInstruments::take(after, m)))
					lookAt(state, shown[i]);
			wear(state);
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

	void EditHistory::bringInstrument(PatternId id, const PatternInstrument &instrument)
	{
		if (!sequence || !id.valid() || id.track != instrument.from.track)
			return;
		if (id.scene == processor.getSequencerData().editedScene.load())
		{
			sequence->brought = id;
			sequence->sound = processor.currentSound();
		}
		processor.bringInstrument(id, instrument);
	}

	void EditHistory::endSequence(int series)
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
		if (before.sound)
		{
			after.brought = before.brought;
			after.sound = processor.currentSound();
		}
		if (before.scene.sameMusic(after.scene) && before.live == after.live && before.scene.timing == after.scene.timing &&
			before.mute == after.mute && before.solo == after.solo && before.sound == after.sound &&
			(!wholeScene || (before.scene.sound == after.scene.sound && before.selected == after.selected)))
			return;
		++revision;
		auto from = std::make_shared<const SequenceEdit>(std::move(before));
		if (series != 0 && series == lastSeries && cursor == actions.size() && cursor > 0 && seriesStart->target == after.target)
		{
			from = seriesStart;
			actions.pop_back();
			--cursor;
		}
		record([this, from, after = std::move(after), whole = wholeScene](bool redo)
		{
			restoreGrid(redo ? after : *from, redo ? *from : after, whole);
			++revision;
		});
		lastSeries = series;
		seriesStart = std::move(from);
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
		if (!whole && target.sound)
			bringBack(*target.sound, target.brought);
	}
}

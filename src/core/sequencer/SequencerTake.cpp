// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/sequencer/SequencerTake.h"
#include <utility>
#include "PluginProcessor.h"
#include "core/drums/DrumKit.h"
#include "core/strings/ModuleStrings.h"
#include "core/rolls/RollSwitch.h"
#include "core/sequencer/PatternBank.h"

namespace instrument
{
	SequencerTake::SequencerTake(GrmMonolithAudioProcessor &owner, PhraseRecorder &recorder) : processor(owner), data(owner.getSequencerData()), tape(recorder) {}

	void SequencerTake::start()
	{
		finish();
		rolling = false;
		listen();
		tape.arm(true);
		open();
	}

	PatternId SequencerTake::played(int track) const
	{
		const auto heard = data.heardOn(track);
		return heard.valid() ? heard : data.shown(track);
	}

	unsigned SequencerTake::listeners() const
	{
		unsigned armed = 0u, alone = 0u;
		for (int t = 0; t < place::SEATED; ++t)
		{
			armed |= data.tracks[static_cast<std::size_t>(t)].armed.load() ? 1u << t : 0u;
			alone |= ModuleStrings(processor.getAPVTS(), t).playsItself() ? 1u << t : 0u;
		}
		return (armed != 0u ? armed : 1u << processor.viewState().module.load()) & ~alone;
	}

	void SequencerTake::listen()
	{
		const auto &view = processor.viewState();
		tape.rewrite(view.recordRewrites.load() ? view.rewriteMode.load() : -1, view.recordGrid.load());
		tape.listenTo(listeners());
	}

	TakeRules SequencerTake::rulesOf(int track) const
	{
		const auto &view = processor.viewState();
		const auto grid = data.trackGrid(patterns[static_cast<std::size_t>(track)]);
		TakeRules rules;
		rules.strokes = track < place::SEATED && DrumKit(processor, track).plays();
		rules.grid.triplets = grid.triplets;
		if (view.recordGrid.load())
			rules.grid.grid = grid.quarters() * (grid.triplets ? 1.5 : 1.0); // three in the time of two
		return rules;
	}

	void SequencerTake::finish()
	{
		if (!isOn())
			return;
		commit();
		tape.arm(false);
		patterns = {};
	}

	void SequencerTake::forget()
	{
		tape.arm(false);
		patterns = {};
		takes = {};
		steps = {};
		scribes = {};
		before = {};
	}

	void SequencerTake::open()
	{
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			const auto id = patterns[static_cast<std::size_t>(t)] = played(t);
			steps[static_cast<std::size_t>(t)].open(id);
			auto &kept = before[static_cast<std::size_t>(t)];
			kept = data.phrases.get(id);
			if (data.phrases.moves(id))
				continue;
			// The curves of a phrase that was put aside stay silent.
			auto phrase = kept != nullptr ? *kept : Phrase{};
			if (kept == nullptr)
				phrase.length = phrase.loopEnd = PHRASE_DEFAULT_BARS * data.trackGrid(id).barQuarters();
			phrase.curves = {};
			phrase.automates = true;
			data.phrases.set(id, std::move(phrase));
		}
	}

	SungWord SequencerTake::wordOf(const PhraseTouch &touch, Phrase &phrase) const
	{
		SungWord word;
		if (touch.word < 0 || !place::isModule(touch.track))
			return word;
		if (touch.holds)
		{
			word.holds = word.sounds.tied = true;
			return word;
		}
		const auto &text = processor.keyTexts().get(touch.track);
		if (text == nullptr || touch.word >= static_cast<int>(text->syllables.size()))
			return word;
		const auto &sung = text->syllables[static_cast<std::size_t>(touch.word)];
		word = sung.word;
		if (sung.waits)
			if (const auto it = std::find(phrase.waiting.begin(), phrase.waiting.end(), word); it != phrase.waiting.end())
				phrase.waiting.erase(it);
		word.line = 0;
		word.parted = false;
		return word;
	}

	// Its words need a Voice roll: one comes where there were steps or notes, which stay. A Paint roll keeps its own notes, as they are played.
	bool SequencerTake::sing(int track, const MouthScribe::Notes &said, Phrase &phrase)
	{
		if (said.empty() || phrase.locked[NOTE_LANE] || (phrase.enabled && phrase.paint))
			return false;
		const auto t = static_cast<std::size_t>(track);
		if (!phrase.enabled || !(phrase.voice || phrase.drone))
			phrase = RollSwitch::to(RollKind::Voice, &phrase, data.steps(patterns[t]), data.trackGrid(patterns[t]));
		for (const auto &one : said)
		{
			takes[t].obey(rulesOf(track));
			PhraseTouch touch{LfoNone, one.from.position, one.from.song, one.velocity, one.key, track, one.startsRewrite};
			takes[t].add(touch, phrase, one.word);
			touch = {LfoNone, one.to.position, one.to.song, 0.0f, one.key, track};
			takes[t].add(touch, phrase);
		}
		return true;
	}

	void SequencerTake::drain()
	{
		std::array<Phrase, SEQ_TRACKS> phrases;
		std::array<bool, SEQ_TRACKS> changed{};
		const auto edit = [&](std::size_t t) -> Phrase &
		{
			if (!std::exchange(changed[t], true))
				phrases[t] = data.phrases.edit(patterns[t]);
			return phrases[t];
		};
		PhraseTouch touch;
		while (tape.pull(touch))
		{
			const auto t = static_cast<std::size_t>(touch.track);
			if (touch.target == PhraseTouch::ERASE_STEP || touch.target == PhraseTouch::ERASE_NOTES)
			{
				if (touch.pattern != patterns[t].index())
					continue;
				if (touch.target == PhraseTouch::ERASE_STEP)
					steps[t].erase(touch.note, data);
				else
					PhraseTake::erase(edit(t), touch.position, touch.through);
				continue;
			}
			const bool key = touch.target == LfoNone, pressed = key && touch.value > 0.0f;
			if (key && (!pressed || !data.phrases.enabled(patterns[t]))) // a key is let go where it was pressed
				steps[t].add(touch, rulesOf(touch.track), data);
			if (key && !(pressed ? data.phrases.enabled(patterns[t]) : takes[t].holds(touch.note)))
				continue;
			auto &phrase = edit(t);
			if (pressed)
			{
				takes[t].obey(rulesOf(touch.track));
				phrase.chords |= phrase.notes.empty(); // the hands of the keyboard hold several keys
			}
			takes[t].add(touch, phrase, pressed ? wordOf(touch, phrase) : SungWord{});
		}
		SungTouch sung;
		while (tape.pull(sung))
		{
			const auto t = static_cast<std::size_t>(sung.track);
			if (const auto said = scribes[t].add(sung, 60.0 / data.displayedTempo()); !said.empty())
				sing(sung.track, said, edit(t));
		}
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			const auto i = static_cast<std::size_t>(t);
			const bool heard = data.hears(patterns[i]);
			steps[i].follow(heard ? data.stepOf(t) : -1, data);
			if (takes[i].waits())
			{
				if (!changed[i])
					phrases[i] = data.phrases.edit(patterns[i]);
				changed[i] = takes[i].follow(heard ? data.phrasePositions[i].load() : -1.0, phrases[i]) || changed[i];
			}
			if (changed[i])
				data.phrases.set(patterns[i], std::move(phrases[i]));
		}
	}

	void SequencerTake::commit()
	{
		drain();
		std::array<Phrase, SEQ_TRACKS> taken;
		std::array<std::map<int, StepValues>, SEQ_TRACKS> written;
		std::array<bool, SEQ_TRACKS> changed{};
		bool any = false;
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			const auto i = static_cast<std::size_t>(t);
			taken[i] = data.phrases.edit(patterns[i]);
			if (place::isModule(t))
				sing(t, scribes[i].finish({tape.lastPlace(i), tape.lastBeat(i)}), taken[i]);
			takes[i].finish(taken[i], tape.lastBeat(i));
			const auto &old = before[i];
			const bool opened = old == nullptr || !old->moves(); // for this take
			changed[i] = opened ? taken[i].enabled || taken[i].hasCurves() : !(taken[i] == *old);
			data.phrases.restore(patterns[i], old);
			before[i] = nullptr;
			written[i] = steps[i].finish(data);
			any |= changed[i] || !written[i].empty();
		}
		if (!any)
			return;
		processor.edits().beginSequence(patterns.front().scene);
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			const auto i = static_cast<std::size_t>(t);
			if (changed[i])
				data.phrases.set(patterns[i], std::move(taken[i]));
			for (const auto &[step, values] : written[i])
				PatternBank::write(values, data.steps(patterns[i])[static_cast<std::size_t>(step)]);
		}
		processor.edits().endSequence();
	}

	void SequencerTake::advance()
	{
		if (!isOn())
			return;
		listen();
		const bool playing = data.heardOn(0).valid();
		bool another = false;
		for (int t = 0; t < SEQ_TRACKS && playing; ++t)
			another |= played(t) != patterns[static_cast<std::size_t>(t)];
		if (another)
		{
			commit();
			open();
		}
		drain();
		if (rolling && !playing)
			return finish();
		rolling = playing;
	}
}

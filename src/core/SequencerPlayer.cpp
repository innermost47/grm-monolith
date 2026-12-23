// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/SequencerPlayer.h"

namespace instrument
{
	void SequencerPlayer::reset()
	{
		scheduler.reset();
		barSteps = SEQ_STEPS;
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			heldStep[t] = 0;
			sounding[t] = tied[t] = false;
		}
		launcher.reset();
		patternStep = 0;
		livePattern = -1;
		if (sounds != nullptr)
			sounds->reset();
	}

	int SequencerPlayer::schedule(const TransportState &transport, double sampleRate, int numSamples, bool allowLateKey)
	{
		barSteps = transport.grid.barSteps();
		return scheduler.process(transport, sampleRate, numSamples, events, MAX_STEP_EVENTS_PER_BLOCK, allowLateKey);
	}

	void SequencerPlayer::patternKey(int note, bool pressed, SequencerData &data, Engine &engine)
	{
		const int pattern = note - SEQ_PATTERN_KEY_FIRST;
		if (pattern < 0 || pattern >= SEQ_PATTERNS)
			return;
		if (data.liveMode.load())
		{
			if (pressed)
			{
				if (sounds != nullptr)
					sounds->request(pattern);
				data.livePendingPattern.store(pattern);
			}
			return; // launch notes are momentary; the pattern keeps playing until another one is launched
		}
		patternKey(note, pressed, engine);
	}

	void SequencerPlayer::patternKey(int note, bool pressed, Engine &engine)
	{
		const int pattern = note - SEQ_PATTERN_KEY_FIRST;
		if (pattern < 0 || pattern >= SEQ_PATTERNS)
			return;
		if (pressed)
		{
			// A repeated note-on for the active key must not rewind the running pattern.
			if (pattern == launcher.playing())
				return;
			launcher.press(pattern);
			patternStep = 0;
			releaseAll(engine);
		}
		else if (launcher.release(pattern))
		{
			patternStep = 0;
			releaseAll(engine);
		}
		if (sounds != nullptr)
			sounds->request(launcher.next()); // solve before the next sequencer step
	}

	void SequencerPlayer::playStep(SequencerData &data, Engine &engine, int step, bool patternsMode)
	{
		const bool bar = step % barSteps == 0; // what was asked for starts there, wherever its pattern stands
		bool launched = false;
		if (bar)
			for (auto &track : data.tracks)
				track.running.store(track.requested.load());
		const bool liveMode = data.liveMode.load();
		if (!liveMode)
		{
			livePattern = -1;
			data.livePendingPattern.store(-1);
		}
		else if (bar)
		{
			const int requested = data.livePendingPattern.exchange(-1);
			if (requested >= 0 && requested < SEQ_PATTERNS && (step == 0 || requested != livePattern))
			{
				launched = true;
				livePattern = requested;
				data.selectPattern(requested);
				releaseAll(engine);
			}
		}
		if (liveMode && livePattern < 0)
		{
			livePattern = data.editedPattern.load();
		}

		const bool liveLaunchActive = liveMode && livePattern >= 0;
		const int pattern = liveLaunchActive ? livePattern : patternsMode ? launcher.playing() : data.editedPattern.load();
		data.playingPattern.store(pattern);
		if (pattern < 0)
		{
			data.currentStep.store(-1);
			releaseAll(engine);
			return;
		}

		const int patternPosition = (patternsMode && !liveLaunchActive ? patternStep : launched ? 0 : step) % data.grid(pattern).count();
		data.currentStep.store(patternPosition);
		if ((patternsMode || liveLaunchActive) && patternPosition == 0 && sounds != nullptr)
			sounds->startPattern(pattern, engine); // its own sound, before its first note
		if (patternsMode)
			++patternStep;

		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			if (data.phrases.enabled(pattern, t))
			{
				// PhrasePlayer has this track.
				if (sounding[t])
					engine.releaseSequencerModule(t);
				heldStep[t] = 0;
				sounding[t] = tied[t] = false;
				continue;
			}
			const int count = data.trackGrid(pattern, t).count(), place = patternPosition % count;
			const auto &s = data.steps(pattern, t)[static_cast<size_t>(place)];
			const bool enabled = data.tracks[t].running.load() && engine.acceptsStep(t) && data.isAudible(t);
			const bool strikes = enabled && s.gate.load() && engine.strikes(t, s.note.load());
			if (strikes)
				engine.strikeSequencerModule(t, s.note.load(), s.velocity.load()); // beside the melody: a rest for it
			const bool plays = enabled && s.gate.load() && !strikes;
			// A held attack crosses rests and its own loop boundary, until another attack or a stop.
			if (enabled && sounding[t] && heldStep[t] && heldPattern[t] == pattern)
			{
				const int previous = heldStep[t] - 1;
				const auto &source = data.steps(pattern, t)[previous];
				if (previous < count && source.gate.load() && source.hold.load() && (!plays || previous == place))
					continue;
			}
			heldStep[t] = plays && s.hold.load() ? place + 1 : 0;
			heldPattern[t] = pattern;
			if (plays && sounding[t] && tied[t])
				engine.glideSequencerModule(t, s.note.load(), s.velocity.load(), data.touch(pattern, t, place));
			else
			{
				if (sounding[t])
					engine.releaseSequencerModule(t);
				if (plays)
					engine.triggerSequencerModule(t, s.note.load(), s.velocity.load(), data.touch(pattern, t, place));
			}
			sounding[t] = plays;
			tied[t] = plays && s.slide.load();
		}
	}

	void SequencerPlayer::releaseAll(Engine &engine)
	{
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			if (sounding[t])
				engine.releaseSequencerModule(t);
			heldStep[t] = 0;
			sounding[t] = false;
			tied[t] = false;
		}
	}

	void SequencerPlayer::transportStopped(SequencerData &data, Engine &engine)
	{
		releaseAll(engine);
		for (auto &track : data.tracks)
			track.running.store(track.requested.load());
		patternStep = 0;
		livePattern = -1;

		const int pending = data.livePendingPattern.exchange(-1);
		if (pending >= 0 && pending < SEQ_PATTERNS)
		{
			data.selectPattern(pending);
			if (sounds != nullptr)
				sounds->request(pending);
		}
	}
}

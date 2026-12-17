// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/SequencerPlayer.h"

namespace instrument
{
	void SequencerPlayer::reset()
	{
		scheduler.reset();
		launcher.reset();
		patternStep = 0;
		livePattern = -1;
		liveStep = 0;
		if (sounds != nullptr)
			sounds->reset();
	}

	int SequencerPlayer::schedule(const TransportState &transport, double sampleRate, int numSamples, bool allowLateKey)
	{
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
		const bool liveMode = data.liveMode.load();
		if (!liveMode)
		{
			livePattern = -1;
			liveStep = 0;
			data.livePendingPattern.store(-1);
		}
		else if (step == 0)
		{
			const int requested = data.livePendingPattern.exchange(-1);
			if (requested >= 0 && requested < SEQ_PATTERNS)
			{
				livePattern = requested;
				liveStep = 0;
				data.editedPattern.store(requested);
				releaseAll(engine);
			}
		}
		if (liveMode && livePattern < 0)
		{
			livePattern = data.editedPattern.load();
			liveStep = 0;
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

		const int patternPosition = liveLaunchActive ? liveStep : patternsMode ? patternStep : step;
		data.currentStep.store(patternPosition);
		if ((patternsMode || liveLaunchActive) && patternPosition == 0 && sounds != nullptr)
			sounds->startPattern(pattern, engine); // its own sound, before its first note
		if (patternsMode)
			patternStep = (patternStep + 1) % SEQ_STEPS;
		if (liveLaunchActive)
			liveStep = (liveStep + 1) % SEQ_STEPS;

		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			const auto &s = data.steps(pattern, t)[static_cast<size_t>(patternPosition)];
			const bool plays = data.isAudible(t) && s.gate.load();
			if (plays && sounding[t] && tied[t])
				engine.glideSequencerModule(t, s.note.load(), s.velocity.load(), s.strikeZone.load(), s.hardness.load());
			else
			{
				if (sounding[t])
					engine.releaseSequencerModule(t);
				if (plays)
					engine.triggerSequencerModule(t, s.note.load(), s.velocity.load(), s.strikeZone.load(), s.hardness.load());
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
			sounding[t] = false;
			tied[t] = false;
		}
	}

	void SequencerPlayer::transportStopped(SequencerData &data, Engine &engine)
	{
		releaseAll(engine);
		patternStep = 0;
		livePattern = -1;
		liveStep = 0;

		const int pending = data.livePendingPattern.exchange(-1);
		if (pending >= 0 && pending < SEQ_PATTERNS)
		{
			data.editedPattern.store(pending);
			if (sounds != nullptr)
				sounds->request(pending);
		}
	}
}

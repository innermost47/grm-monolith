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
		if (sounds != nullptr)
			sounds->reset();
	}

	int SequencerPlayer::schedule(const TransportState &transport, double sampleRate, int numSamples)
	{
		return scheduler.process(transport, sampleRate, numSamples, events, MAX_STEP_EVENTS_PER_BLOCK);
	}

	void SequencerPlayer::patternKey(int note, bool pressed, Engine &engine)
	{
		const int pattern = note - SEQ_PATTERN_KEY_FIRST;
		if (pattern < 0 || pattern >= SEQ_PATTERNS)
			return;
		if (pressed)
		{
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
		const int pattern = patternsMode ? launcher.playing() : data.editedPattern.load();
		data.playingPattern.store(pattern);
		if (pattern < 0)
		{
			data.currentStep.store(-1);
			releaseAll(engine);
			return;
		}

		const int patternPosition = patternsMode ? patternStep : step;
		data.currentStep.store(patternPosition);
		if (patternsMode && patternPosition == 0 && sounds != nullptr)
			sounds->startPattern(pattern, engine); // its own sound, before its first note
		if (patternsMode)
			patternStep = (patternStep + 1) % SEQ_STEPS;

		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			const auto &s = data.steps(pattern, t)[static_cast<size_t>(patternPosition)];
			const bool plays = data.isAudible(t) && s.gate.load();
			if (plays && sounding[t] && tied[t])
				engine.glideSequencerModule(t, s.note.load(), s.velocity.load());
			else
			{
				if (sounding[t])
					engine.releaseSequencerModule(t);
				if (plays)
					engine.triggerSequencerModule(t, s.note.load(), s.velocity.load());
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
}

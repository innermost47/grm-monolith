// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/SequencerPlayer.h"

namespace instrument
{
	void SequencerPlayer::reset()
	{
		scheduler.reset();
	}

	int SequencerPlayer::schedule(const TransportState &transport, double sampleRate, int numSamples)
	{
		return scheduler.process(transport, sampleRate, numSamples, events, MAX_STEP_EVENTS_PER_BLOCK);
	}

	void SequencerPlayer::playStep(SequencerData &data, Engine &engine, int step)
	{
		data.currentStep.store(step);
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			const auto &s = data.tracks[t].steps[step];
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

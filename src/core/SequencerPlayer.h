// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/CoreConstants.hpp"
#include "core/Engine.h"
#include "core/PatternLauncher.h"
#include "core/PatternSoundSwitch.h"
#include "core/StepScheduler.h"
#include "models/SequencerData.h"
#include "models/StepEvent.hpp"
#include "models/TransportState.hpp"

namespace instrument
{
	// Turns the transport into sample-accurate sequencer steps and plays them on the engine. A step's note
	// lasts until the next step boundary (bowed, blown and sung notes sustain for the whole step); a slide ties it
	// to the next played note, which glides in without a new attack. In the notes' MIDI mode it plays the edited
	// pattern; in the patterns' mode, a key launches immediately and step 0 plays at the next transport step.
	// Audio thread only, never allocates.
	class SequencerPlayer
	{
	public:
		void reset();
		// The patterns' own sounds, switched at their first step (none: every pattern plays the current sound).
		void attachSounds(PatternSoundSwitch *soundSwitch) { sounds = soundSwitch; }

		// Finds this block's step boundaries; returns how many there are.
		int schedule(const TransportState &transport, double sampleRate, int numSamples, bool allowLateKey);
		const StepEvent &event(int index) const { return events[index]; }

		// Plays every audible (see SequencerData), gated track of `step` in the pattern of the MIDI mode: a track tied
		// by the previous step's slide glides to its new note, the others release their note and trigger the new one.
		void playStep(SequencerData &data, Engine &engine, int step, bool patternsMode);

		// The patterns' mode: a key launches immediately, or queues for the next bar in Live mode.
		void patternKey(int note, bool pressed, SequencerData &data, Engine &engine);
		// Immediate-launch overload for callers that do not provide sequencer state.
		void patternKey(int note, bool pressed, Engine &engine);

		// Releases every sounding step note (transport stopped).
		void releaseAll(Engine &engine);
		// Stops Live playback and applies any queued pattern as the new selection.
		void transportStopped(SequencerData &data, Engine &engine);

	private:
		StepScheduler scheduler;
		PatternLauncher launcher;
		PatternSoundSwitch *sounds = nullptr;
		StepEvent events[MAX_STEP_EVENTS_PER_BLOCK];
		bool sounding[SEQ_TRACKS] = {false, false, false, false};
		bool tied[SEQ_TRACKS] = {false, false, false, false}; // the sounding note slides into the next one
		int patternStep = 0; // since a key launched it: each track finds its own place in it
		int barSteps = SEQ_STEPS;
		int heldStep[SEQ_TRACKS]{};
		int heldPattern[SEQ_TRACKS]{};
		int livePattern = -1;
	};
}

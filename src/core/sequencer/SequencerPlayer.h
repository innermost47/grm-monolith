// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"
#include "core/engine/Engine.h"
#include "core/sequencer/PatternCue.h"
#include "core/scenes/SceneLauncher.h"
#include "core/scenes/SceneSoundSwitch.h"
#include "core/sequencer/StepScheduler.h"
#include "models/sequencer/SequencerData.h"
#include "models/sequencer/StepEvent.hpp"
#include "models/sequencer/TransportState.hpp"

namespace instrument
{
	class PhraseRecorder;

	// Turns the transport into sample-accurate sequencer steps and plays them on the engine. A step's note
	// lasts until the next step boundary (bowed, blown and sung notes sustain for the whole step); a slide ties it
	// to the next played note, which glides in without a new attack. In the notes' MIDI mode it plays the edited
	// scene; in the scenes' mode, a key launches immediately and step 0 plays at the next transport step.
	// Audio thread only, never allocates.
	class SequencerPlayer
	{
	public:
		explicit SequencerPlayer(PatternCue &playing) : cue(playing) {}
		void reset();
		// The scenes' own sounds, switched at their first step (none: every scene plays the current sound).
		void attachSounds(SceneSoundSwitch *soundSwitch) { sounds = soundSwitch; }

		// Finds this block's step boundaries; returns how many there are.
		int schedule(const TransportState &transport, double sampleRate, int numSamples, bool allowLateKey);
		const StepEvent &event(int index) const { return events[index]; }

		void followPatterns(SequencerData &data, Engine &engine, double ppq);

		// Plays every audible (see SequencerData), gated track of `step` in the scene of the MIDI mode: a track tied
		// by the previous step's slide glides to its new note, the others release their note and trigger the new one.
		void playStep(SequencerData &data, Engine &engine, const StepEvent &event, bool scenesMode, PhraseRecorder *recorder = nullptr);

		// The scenes' mode: a key launches immediately, or queues for the next bar in Live mode.
		void sceneKey(int note, bool pressed, SequencerData &data, Engine &engine);
		// Immediate-launch overload for callers that do not provide sequencer state.
		void sceneKey(int note, bool pressed, Engine &engine);

		// Releases every sounding step note (transport stopped).
		void releaseAll(Engine &engine);
		// Stops Live playback and applies any queued scene as the new selection.
		void transportStopped(SequencerData &data, Engine &engine);

	private:
		PatternCue &cue;
		StepScheduler scheduler;
		SceneLauncher launcher;
		SceneSoundSwitch *sounds = nullptr;
		StepEvent events[MAX_STEP_EVENTS_PER_BLOCK];
		bool sounding[SEQ_TRACKS]{};
		bool tied[SEQ_TRACKS]{}; // the sounding note slides into the next one
		int sceneStep = 0; // since a key launched it: each track finds its own place in it
		int barSteps = SEQ_STEPS;
		int heldStep[SEQ_TRACKS]{};
		PatternId heldPattern[SEQ_TRACKS]{};
		int liveScene = -1;
	};
}

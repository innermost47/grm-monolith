// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/sequencer/SequencerPlayer.h"
#include "core/engine/Engine.h"
#include "core/rolls/PhraseRecorder.h"
#include <utility>
#include <algorithm>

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
		sceneStep = 0;
		liveScene = -1;
		if (sounds != nullptr)
			sounds->reset();
	}

	int SequencerPlayer::schedule(const TransportState &transport, double sampleRate, int numSamples, bool allowLateKey)
	{
		barSteps = transport.grid.barSteps();
		return scheduler.process(transport, sampleRate, numSamples, events, MAX_STEP_EVENTS_PER_BLOCK, allowLateKey);
	}

	void SequencerPlayer::sceneKey(int note, bool pressed, SequencerData &data, Engine &engine)
	{
		const int scene = note - SEQ_SCENE_KEY_FIRST;
		if (scene < 0 || scene >= SEQ_SCENES)
			return;
		if (data.liveMode.load())
		{
			if (pressed)
			{
				if (sounds != nullptr)
					sounds->request(scene);
				data.livePendingScene.store(scene);
			}
			return; // launch notes are momentary; the scene keeps playing until another one is launched
		}
		sceneKey(note, pressed, engine);
	}

	void SequencerPlayer::sceneKey(int note, bool pressed, Engine &engine)
	{
		const int scene = note - SEQ_SCENE_KEY_FIRST;
		if (scene < 0 || scene >= SEQ_SCENES)
			return;
		if (pressed)
		{
			// A repeated note-on for the active key must not rewind the running scene.
			if (scene == launcher.playing())
				return;
			launcher.press(scene);
			sceneStep = 0;
			releaseAll(engine);
		}
		else if (launcher.release(scene))
		{
			sceneStep = 0;
			releaseAll(engine);
		}
		if (sounds != nullptr)
			sounds->request(launcher.next()); // solve before the next sequencer step
	}

	void SequencerPlayer::playStep(SequencerData &data, Engine &engine, const StepEvent &event, bool scenesMode, PhraseRecorder *recorder)
	{
		const int step = event.step;
		const bool bar = step % barSteps == 0; // what was asked for starts there, wherever its scene stands
		bool launched = false;
		if (bar)
			for (auto &track : data.tracks)
				track.running.store(track.requested.load());
		const bool liveMode = data.liveMode.load();
		if (!liveMode)
		{
			liveScene = -1;
			data.livePendingScene.store(-1);
		}
		else if (bar)
		{
			const int requested = data.livePendingScene.exchange(-1);
			if (requested >= 0 && requested < SEQ_SCENES && (step == 0 || requested != liveScene))
			{
				launched = true;
				liveScene = requested;
				data.selectScene(requested);
				releaseAll(engine);
			}
		}
		if (liveMode && liveScene < 0)
		{
			liveScene = data.editedScene.load();
		}

		const bool liveLaunchActive = liveMode && liveScene >= 0;
		const int scene = liveLaunchActive ? liveScene : scenesMode ? launcher.playing() : data.editedScene.load();
		data.playingScene.store(scene);
		cue.enter(scene, scenesMode || liveMode ? event.ppq : 0.0); // written on the time line of the song, or launched here
		const unsigned changed = cue.turn(event.ppq, bar);
		if (scene < 0)
		{
			data.currentStep.store(-1);
			releaseAll(engine);
			return;
		}

		const int scenePosition = (scenesMode && !liveLaunchActive ? sceneStep : launched ? 0 : step) % cue.grid(scene).count();
		data.currentStep.store(scenePosition);
		if ((scenesMode || liveLaunchActive) && scenePosition == 0 && sounds != nullptr)
			sounds->startScene(scene, engine); // its own sound, before its first note
		if (sounds != nullptr && (changed || bar || scenePosition == 0))
			sounds->turnPatterns(scene, engine); // and the instruments of the patterns that come in
		if (scenesMode)
			++sceneStep;

		const auto &written = std::as_const(data); // it never makes room for a pattern
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			const auto pattern = cue.pattern(t);
			const int count = data.trackGrid(pattern).count(), place = cue.place(t, scenePosition, event.ppq);
			data.places[t].store(place, std::memory_order_relaxed);
			if (data.phrases.enabled(pattern))
			{
				// PhrasePlayer has this track.
				if (sounding[t])
					engine.releaseSequencerModule(t);
				heldStep[t] = 0;
				sounding[t] = tied[t] = false;
				continue;
			}
			const auto &s = written.steps(pattern)[static_cast<size_t>(place)];
			const bool erased = recorder && recorder->armed() && recorder->sweepStep(pattern, place, event.ppq - cue.origin(t), data.trackGrid(pattern));
			const bool enabled = !erased && data.tracks[t].running.load() && engine.parts().acceptsStep(t) && data.isAudible(t);
			const bool strikes = enabled && s.gate.load() && engine.parts().strikes(t, s.note.load());
			if (strikes)
				engine.strikeSequencerModule(t, s.note.load(), s.velocity.load()); // beside the melody: a rest for it
			const bool plays = enabled && s.gate.load() && !strikes;
			// A held attack crosses rests and its own loop boundary, until another attack or a stop.
			if (enabled && sounding[t] && heldStep[t] && heldPattern[t] == pattern)
			{
				const int previous = heldStep[t] - 1;
				const auto &source = written.steps(pattern)[static_cast<size_t>(previous)];
				if (previous < count && source.gate.load() && source.hold.load() && (!plays || previous == place))
					continue;
			}
			heldStep[t] = plays && s.hold.load() ? place + 1 : 0;
			heldPattern[t] = pattern;
			if (plays && sounding[t] && tied[t] && !(changed & (1u << t)))
				engine.glideSequencerModule(t, s.note.load(), s.velocity.load(), data.touch(pattern, place));
			else
			{
				if (sounding[t])
					engine.releaseSequencerModule(t);
				if (plays)
					engine.triggerSequencerModule(t, s.note.load(), s.velocity.load(), data.touch(pattern, place));
			}
			sounding[t] = plays;
			tied[t] = plays && s.slide.load();
		}
	}

	void SequencerPlayer::followPatterns(SequencerData &data, Engine &engine, double ppq)
	{
		if (data.liveMode.load())
			return;
		const unsigned changed = cue.turn(ppq, false);
		if (!changed)
			return;
		if (sounds != nullptr)
			sounds->turnPatterns(cue.scene(), engine);
		for (int t = 0; t < SEQ_TRACKS; ++t)
			if (changed & (1u << t))
			{
				if (sounding[t])
					engine.releaseSequencerModule(t);
				sounding[t] = tied[t] = false;
				heldStep[t] = 0;
				data.places[t].store(cue.place(t, std::max(0, data.currentStep.load()), ppq));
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
		sceneStep = 0;
		liveScene = -1;

		const int pending = data.livePendingScene.exchange(-1);
		if (pending >= 0 && pending < SEQ_SCENES)
		{
			data.selectScene(pending);
			if (sounds != nullptr)
				sounds->request(pending);
		}
	}
}

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <memory>
#include <numeric>
#include <juce_core/juce_core.h>
#include "core/CoreConstants.hpp"
#include "core/SceneSounds.h"
#include "core/PhraseBank.h"
#include "models/SceneState.hpp"
#include "models/StepTouch.hpp"
#include "models/TrackState.hpp"
#include "models/SequencerGrid.hpp"

namespace instrument
{
	// Lock-free sequencer state shared between the UI thread and the audio thread.
	// The legacy session tempo seeds new scenes. Host tempo is never saved over a scene.
	struct SequencerData
	{
		using TrackSteps = SceneState::TrackSteps;

		std::unique_ptr<SceneState[]> scenes = std::make_unique<SceneState[]>(SEQ_SCENES);
		std::array<TrackState, SEQ_TRACKS> tracks;
		std::atomic<int> editedScene{0};	// the scene the grid shows, and plays in the notes' MIDI mode
		std::atomic<int> playingScene{-1}; // the scene the audio thread plays (-1: none), for the interface
		std::atomic<bool> liveMode{false};	// clicking a scene queues it for the next bar
		std::atomic<int> livePendingScene{-1}; // UI -> audio thread; -1: no queued launch

		// Each scene's own sound (SceneSounds). SceneSoundSync keeps the selected scene in the parameters
		// for the interface; SceneSoundSwitch changes the audio sound at scene boundaries.
		SceneSounds sounds;
		PhraseBank phrases; // tracks that play a phrase instead of their steps
		std::atomic<int> phraseScene{-1};	// the scene whose phrases the audio plays, and where each stands
		std::array<std::atomic<double>, SEQ_TRACKS> phrasePositions; // -1: silent track
		std::atomic<int> soundScene{-1};	// scenes' mode: the scene whose sound the audio plays (-1: none yet)
		std::atomic<int> requestedSound{-1}; // scenes' mode: the scene a held key asks for, solved ahead
		// Raised each time a scene's sound is written into the parameters: models solved from the parameters
		// before that are stale (SceneSoundSwitch).
		std::atomic<std::uint32_t> soundGeneration{0};
		std::atomic<bool> isPlaying{false};
		std::atomic<bool> hostPlaying{false}; // the host transport, independent of whether a scene is launched
		std::atomic<float> bpm{120.0f};
		std::atomic<int> hostMeter{SequencerGrid::common};
		std::atomic<float> hostTempo{0.f};
		SceneTiming timing(int scene) const
		{
			auto value = scenes[scene].timing.load();
			if (value.tempo <= 0.f)
				value.tempo = bpm.load();
			return value;
		}
		SceneTiming timing() const { return timing(editedScene.load()); }
		void selectScene(int scene);
		void setTiming(SceneTiming value);
		// How a track of a scene is divided, and its bars. The scene itself lasts until all its tracks start again together.
		SequencerGrid trackGrid(int scene, int trackIdx) const
		{
			const auto value = timing(scene);
			SequencerGrid grid{value.meter ? value.meter : hostMeter.load(), value.triplets};
			grid.bars = std::clamp(scenes[scene].bars[static_cast<size_t>(trackIdx)].load(), 1, grid.mostBars());
			return grid;
		}
		SequencerGrid trackGrid(int trackIdx) const { return trackGrid(editedScene.load(), trackIdx); }
		SequencerGrid grid(int scene) const
		{
			auto grid = trackGrid(scene, 0);
			for (int t = 1; t < SEQ_TRACKS; ++t)
				grid.bars = std::lcm(grid.bars, trackGrid(scene, t).bars);
			return grid;
		}
		SequencerGrid grid() const { return grid(editedScene.load()); }
		float displayedTempo() const
		{
			const float host = hostTempo.load();
			return host > 0.f ? host : timing().tempo;
		}
		std::atomic<int> currentStep{-1};	// of the scene that plays, and where a track of it stands
		int stepOf(int trackIdx) const
		{
			const int step = currentStep.load(), scene = playingScene.load();
			return step >= 0 && scene >= 0 ? step % trackGrid(scene, trackIdx).count() : -1;
		}
		std::atomic<int> songPlace{-1};		// where the song is (SongPlace, packed); -1 at rest
		std::atomic<bool> metronome{false}; // of the standalone application

		SequencerData();

		std::unique_ptr<juce::XmlElement> toXml() const;
		void fromXml(const juce::XmlElement &sequencerElement);

		// A track's steps in a scene, or in the edited one.
		TrackSteps &steps(int scene, int trackIdx);
		const TrackSteps &steps(int scene, int trackIdx) const;
		TrackSteps &steps(int trackIdx);
		const TrackSteps &steps(int trackIdx) const;

		// A track plays unless muted, or unless another track is soloed and it is not.
		bool isAudible(int trackIdx) const;

		// The edits below change the edited scene.
		// Sets a step's velocity. Its hardness, linked to the velocity until now, keeps what it was.
		static void setVelocity(StepState &step, float velocity);
		// The knobs the curves of a track aim at, in a scene or in the edited one.
		std::array<std::atomic<int>, SEQ_CURVES> &curveTargets(int scene, int trackIdx) { return scenes[static_cast<size_t>(scene)].curveTargets[static_cast<size_t>(trackIdx)]; }
		std::array<std::atomic<int>, SEQ_CURVES> &curveTargets(int trackIdx) { return curveTargets(editedScene.load(), trackIdx); }
		StepTouch touch(int scene, int trackIdx, int stepIdx) const;
		// A step taken away: its note stays for the next time.
		static void silence(StepState &step);
		// It flows into the next step, or no more. It cannot also hold.
		static void setSlide(StepState &step, bool slides);
		// Shifts the whole melody of a track; refused (returns false) when a note would leave SEQ_NOTE_MIN..SEQ_NOTE_MAX.
		bool transposeTrack(int trackIdx, int semitones);

		void randomizeTrack(int trackIdx);
		void clearTrack(int trackIdx);
		void randomizeAll();
		void clearAll();

		// A whole scene back to its untouched state: no step on, every note at its track's default, no sound.
		void resetScene(int scene);
		static void resetStep(StepState &step, int trackIdx);
		// Whether a scene differs from its untouched state (what the interface marks and a session saves).
		bool isEdited(int scene) const;
		bool isTrackEdited(int scene, int trackIdx) const;

	private:
		static void straightenCurves(StepState &step);
		static bool isUntouched(const StepState &step, int trackIdx);
		static void writePhraseXml(juce::XmlElement &parent, const Phrase &phrase);
		static Phrase readPhraseXml(const juce::XmlElement &phraseXml);
		void writeSceneXml(juce::XmlElement &parent, int scene) const;
		void readTracksXml(const juce::XmlElement &parent, int scene);
		static void writeSoundXml(juce::XmlElement &parent, const SceneSound &sound);
		static SceneSound readSoundXml(const juce::XmlElement &soundXml);
	};
}

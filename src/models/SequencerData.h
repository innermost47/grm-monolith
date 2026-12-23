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
#include "core/PatternSounds.h"
#include "core/PhraseBank.h"
#include "models/PatternState.hpp"
#include "models/StepTouch.hpp"
#include "models/TrackState.hpp"
#include "models/SequencerGrid.hpp"

namespace instrument
{
	// Lock-free sequencer state shared between the UI thread and the audio thread.
	// The legacy session tempo seeds new patterns. Host tempo is never saved over a pattern.
	struct SequencerData
	{
		using TrackSteps = PatternState::TrackSteps;

		std::unique_ptr<PatternState[]> patterns = std::make_unique<PatternState[]>(SEQ_PATTERNS);
		std::array<TrackState, SEQ_TRACKS> tracks;
		std::atomic<int> editedPattern{0};	// the pattern the grid shows, and plays in the notes' MIDI mode
		std::atomic<int> playingPattern{-1}; // the pattern the audio thread plays (-1: none), for the interface
		std::atomic<bool> liveMode{false};	// clicking a pattern queues it for the next bar
		std::atomic<int> livePendingPattern{-1}; // UI -> audio thread; -1: no queued launch

		// Each pattern's own sound (PatternSounds). PatternSoundSync keeps the selected pattern in the parameters
		// for the interface; PatternSoundSwitch changes the audio sound at pattern boundaries.
		PatternSounds sounds;
		PhraseBank phrases; // tracks that play a phrase instead of their steps
		std::atomic<int> phrasePattern{-1};	// the pattern whose phrases the audio plays, and where each stands
		std::array<std::atomic<double>, SEQ_TRACKS> phrasePositions; // -1: silent track
		std::atomic<int> soundPattern{-1};	// patterns' mode: the pattern whose sound the audio plays (-1: none yet)
		std::atomic<int> requestedSound{-1}; // patterns' mode: the pattern a held key asks for, solved ahead
		// Raised each time a pattern's sound is written into the parameters: models solved from the parameters
		// before that are stale (PatternSoundSwitch).
		std::atomic<std::uint32_t> soundGeneration{0};
		std::atomic<bool> isPlaying{false};
		std::atomic<bool> hostPlaying{false}; // the host transport, independent of whether a pattern is launched
		std::atomic<float> bpm{120.0f};
		std::atomic<int> hostMeter{SequencerGrid::common};
		std::atomic<float> hostTempo{0.f};
		PatternTiming timing(int pattern) const
		{
			auto value = patterns[pattern].timing.load();
			if (value.tempo <= 0.f)
				value.tempo = bpm.load();
			return value;
		}
		PatternTiming timing() const { return timing(editedPattern.load()); }
		void selectPattern(int pattern);
		void setTiming(PatternTiming value);
		// How a track of a pattern is divided, and its bars. The pattern itself lasts until all its tracks start again together.
		SequencerGrid trackGrid(int pattern, int trackIdx) const
		{
			const auto value = timing(pattern);
			SequencerGrid grid{value.meter ? value.meter : hostMeter.load(), value.triplets};
			grid.bars = std::clamp(patterns[pattern].bars[static_cast<size_t>(trackIdx)].load(), 1, grid.mostBars());
			return grid;
		}
		SequencerGrid trackGrid(int trackIdx) const { return trackGrid(editedPattern.load(), trackIdx); }
		SequencerGrid grid(int pattern) const
		{
			auto grid = trackGrid(pattern, 0);
			for (int t = 1; t < SEQ_TRACKS; ++t)
				grid.bars = std::lcm(grid.bars, trackGrid(pattern, t).bars);
			return grid;
		}
		SequencerGrid grid() const { return grid(editedPattern.load()); }
		float displayedTempo() const
		{
			const float host = hostTempo.load();
			return host > 0.f ? host : timing().tempo;
		}
		std::atomic<int> currentStep{-1};	// of the pattern that plays, and where a track of it stands
		int stepOf(int trackIdx) const
		{
			const int step = currentStep.load(), pattern = playingPattern.load();
			return step >= 0 && pattern >= 0 ? step % trackGrid(pattern, trackIdx).count() : -1;
		}
		std::atomic<int> songPlace{-1};		// where the song is (SongPlace, packed); -1 at rest
		std::atomic<bool> metronome{false}; // of the standalone application

		SequencerData();

		std::unique_ptr<juce::XmlElement> toXml() const;
		void fromXml(const juce::XmlElement &sequencerElement);

		// A track's steps in a pattern, or in the edited one.
		TrackSteps &steps(int pattern, int trackIdx);
		const TrackSteps &steps(int pattern, int trackIdx) const;
		TrackSteps &steps(int trackIdx);
		const TrackSteps &steps(int trackIdx) const;

		// A track plays unless muted, or unless another track is soloed and it is not.
		bool isAudible(int trackIdx) const;

		// The edits below change the edited pattern.
		// Sets a step's velocity. Its hardness, linked to the velocity until now, keeps what it was.
		static void setVelocity(StepState &step, float velocity);
		// The knobs the curves of a track aim at, in a pattern or in the edited one.
		std::array<std::atomic<int>, SEQ_CURVES> &curveTargets(int pattern, int trackIdx) { return patterns[static_cast<size_t>(pattern)].curveTargets[static_cast<size_t>(trackIdx)]; }
		std::array<std::atomic<int>, SEQ_CURVES> &curveTargets(int trackIdx) { return curveTargets(editedPattern.load(), trackIdx); }
		StepTouch touch(int pattern, int trackIdx, int stepIdx) const;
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

		// A whole pattern back to its untouched state: no step on, every note at its track's default, no sound.
		void resetPattern(int pattern);
		static void resetStep(StepState &step, int trackIdx);
		// Whether a pattern differs from its untouched state (what the interface marks and a session saves).
		bool isEdited(int pattern) const;
		bool isTrackEdited(int pattern, int trackIdx) const;

	private:
		static void straightenCurves(StepState &step);
		static bool isUntouched(const StepState &step, int trackIdx);
		static void writePhraseXml(juce::XmlElement &parent, const Phrase &phrase);
		static Phrase readPhraseXml(const juce::XmlElement &phraseXml);
		void writePatternXml(juce::XmlElement &parent, int pattern) const;
		void readTracksXml(const juce::XmlElement &parent, int pattern);
		static void writeSoundXml(juce::XmlElement &parent, const PatternSound &sound);
		static PatternSound readSoundXml(const juce::XmlElement &soundXml);
	};
}

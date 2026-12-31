// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <memory>
#include <numeric>
#include <juce_core/juce_core.h>
#include "core/engine/CoreConstants.hpp"
#include "core/dice/DiceConstants.hpp"
#include "core/sequencer/PatternStore.h"
#include "core/rolls/PhraseBank.h"
#include "core/scenes/SceneSounds.h"
#include "models/scenes/KnobsHold.hpp"
#include "models/sequencer/PatternId.hpp"
#include "models/rolls/RollKind.hpp"
#include "models/scenes/SceneState.hpp"
#include "models/sequencer/StepTouch.hpp"
#include "models/sequencer/TrackState.hpp"
#include "models/dice/DrawRules.hpp"
#include "models/dice/DrawnStep.hpp"
#include "models/sequencer/SequencerGrid.hpp"

namespace instrument
{
	class AttackField;

	// Lock-free sequencer state shared between the UI thread and the audio thread.
	// The legacy session tempo seeds new scenes. Host tempo is never saved over a scene.
	struct SequencerData
	{
		using TrackSteps = TrackPattern::Steps;
		using ScenePatterns = std::array<PatternId, SEQ_TRACKS>; // one for each track

		std::unique_ptr<SceneState[]> scenes = std::make_unique<SceneState[]>(SEQ_SCENES);
		PatternStore patterns;
		std::array<TrackState, SEQ_TRACKS> tracks;
		std::atomic<int> keyRoot{0}, keyScale; // Paint and random notes (MusicalScales)
		const std::unique_ptr<AttackField> field; // who listens to it includes it: the others are not compiled again with it
		AttackField &feel;
		void setKey(int root, int scale);
		std::atomic<int> editedScene{0};	// the scene the grid shows, and plays in the notes' MIDI mode
		std::atomic<int> playingScene{-1}; // the scene the audio thread plays (-1: none), for the interface
		std::atomic<bool> liveMode{false};	// clicking a scene queues it for the next bar
		std::atomic<int> livePendingScene{-1}; // UI -> audio thread; -1: no queued launch

		// Each scene's own sound (SceneSounds). SceneSoundSync keeps the selected scene in the parameters
		// for the interface; SceneSoundSwitch changes the audio sound at scene boundaries.
		SceneSounds sounds;
		PhraseBank phrases{keyRoot, keyScale}; // patterns that play a phrase instead of their steps
		// What the audio thread plays of each track (PatternCue): the pattern, as an index, -1 at rest; the step it stands on; and
		// where it is in its phrase, -1 for none.
		std::array<std::atomic<int>, SEQ_TRACKS> heard, places;
		std::array<std::atomic<double>, SEQ_TRACKS> phrasePositions;
		struct Held
		{
			std::atomic<int> pattern{-1}; // as an index; -1: none
			int hands = 0;				  // thread of the interface
		};
		using Hands = std::array<Held, SEQ_TRACKS>;
		const std::shared_ptr<Hands> held = std::make_shared<Hands>(); // PatternHold: a window may be closed after the processor
		std::atomic<int> soundScene{-1};	// scenes' mode: the scene whose sound the audio plays (-1: none yet)
		std::atomic<int> requestedSound{-1}; // scenes' mode: the scene a held key asks for, solved ahead
		// Raised each time a scene's sound is written into the parameters: models solved from the parameters
		// before that are stale (SceneSoundSwitch).
		std::atomic<std::uint32_t> soundGeneration{0};
		KnobsHold knobs; // whose sound the parameters are
		// The instruments that the patterns of a scene have: those that are heard, or else those that were chosen.
		Lineup lineupIn(int scene) const;
		std::atomic<unsigned> diceSession{0}; // another project: what the dice remember is of the last one
		// MIDI pads may change participation on the audio thread, even before a step is allocated.
		std::array<DrawRules, PatternId::COUNT> draws;
		DrawRules &drawOf(PatternId id) { return draws[static_cast<size_t>(id.index())]; }
		const DrawRules &drawOf(PatternId id) const { return draws[static_cast<size_t>(id.index())]; }
		DrawRules &drawOf(int track) { return drawOf(shown(track)); }
		const DrawRules &drawOf(int track) const { return drawOf(shown(track)); }
		bool hasSettings(PatternId id) const;
		void inherit(PatternId id, PatternId from);
		std::atomic<bool> isPlaying{false};
		std::atomic<bool> hostPlaying{false}; // the host transport, independent of whether a scene is launched
		std::atomic<float> bpm{120.0f};
		std::atomic<int> hostMeter{SequencerGrid::common};
		std::atomic<float> externalTempo{0.f}; // DAW or Link, never written to a scene
		SceneTiming timing(int scene) const
		{
			auto value = scenes[scene].timing.load();
			if (value.tempo <= 0.f)
				value.tempo = bpm.load();
			return value;
		}
		SceneTiming timing() const { return timing(editedScene.load()); }
		void selectScene(int scene);

		// The pattern that a track plays in a scene, from the next bar on.
		PatternId chosen(int scene, int track) const { return {scene, track, std::clamp(scenes[scene].chosen[static_cast<size_t>(track)].load(), 0, SEQ_PATTERNS - 1)}; }
		// Choosing it launches it: its scene is played live, and what is asked for starts at the next bar.
		PatternId runningPattern(int track) const { return tracks[static_cast<size_t>(track)].running.load() ? heardOn(track) : PatternId{}; }
		bool launches(PatternId id) const { return liveMode.load() && runningPattern(id.track).scene == id.scene; }
		// The pattern that the interface shows and writes: the chosen one or, played live, the one that is heard. PatternHold keeps
		// it there.
		PatternId shown(int track) const;
		ScenePatterns chosenIn(int scene) const;
		void choose(PatternId id); // heard at the next bar when its scene plays
		void show(PatternId id);   // what was just changed is seen, unless that launches it
		// Whether it is the one the audio plays: until its bar comes, the one that is shown may not be.
		bool hears(PatternId id) const { return id.valid() && heard[static_cast<size_t>(id.track)].load() == id.index(); }
		PatternId heardOn(int track) const { return PatternId::at(heard[static_cast<size_t>(track)].load()); }
		bool isHeard() const; // anything at all
		bool together(PatternId id) const; // it plays now or, at rest, it would start with the others

		void setTiming(SceneTiming value);
		// How a pattern is divided, and its bars. The scene itself lasts until all its tracks start again together.
		SequencerGrid trackGrid(PatternId id) const
		{
			if (!id.valid()) // nothing is played there
				return {};
			const auto value = timing(id.scene);
			SequencerGrid grid{value.meter ? value.meter : hostMeter.load(), value.triplets};
			grid.bars = std::clamp(patterns.read(id).bars.load(), 1, grid.mostBars());
			return grid;
		}
		SequencerGrid trackGrid(int trackIdx) const { return trackGrid(shown(trackIdx)); }
		SequencerGrid grid(const ScenePatterns &played) const
		{
			auto grid = trackGrid(played.front());
			for (const auto &id : played)
				grid.bars = std::lcm(grid.bars, trackGrid(id).bars);
			return grid;
		}
		SequencerGrid grid(int scene) const { return grid(chosenIn(scene)); }
		SequencerGrid grid() const { return grid(editedScene.load()); }
		float displayedTempo() const
		{
			const float external = externalTempo.load();
			return external > 0.f ? external : timing().tempo;
		}
		std::atomic<int> currentStep{-1};	// of the scene that plays
		int stepOf(int trackIdx) const { return places[static_cast<size_t>(trackIdx)].load(); }
		std::atomic<int> songPlace{-1};		// where the song is (SongPlace, packed); -1 at rest
		std::atomic<bool> metronome{false}; // of the standalone application

		SequencerData();
		~SequencerData();

		// `workAlone`: what the artist wrote and nothing of the moment (the scene in the window, Live, the metronome, a roll that is
		// only lent), nor the sounds of the scenes (ProjectContent).
		std::unique_ptr<juce::XmlElement> toXml(bool workAlone = false) const;
		void fromXml(const juce::XmlElement &sequencerElement);

		// The steps of a pattern, or of the one a track shows. The first reading makes room for them: the audio thread only takes
		// the constant one.
		TrackSteps &steps(PatternId id) { return patterns.write(id).steps; }
		const TrackSteps &steps(PatternId id) const { return patterns.read(id).steps; }
		TrackSteps &steps(int trackIdx) { return steps(shown(trackIdx)); }
		const TrackSteps &steps(int trackIdx) const { return steps(shown(trackIdx)); }

		// A track plays unless muted, or unless another track is soloed and it is not.
		bool isAudible(int trackIdx) const;

		// The edits below change the edited scene.
		// Sets a step's velocity. Its hardness, linked to the velocity until now, keeps what it was.
		static void setVelocity(StepState &step, float velocity);
		// The knobs the curves of a pattern aim at, or those of the one a track shows.
		std::array<std::atomic<int>, SEQ_CURVES> &curveTargets(PatternId id) { return patterns.write(id).curveTargets; }
		std::array<std::atomic<int>, SEQ_CURVES> &curveTargets(int trackIdx) { return curveTargets(shown(trackIdx)); }
		StepTouch touch(PatternId id, int stepIdx) const;
		// A step taken away: its note stays for the next time.
		static void silence(StepState &step);
		// It flows into the next step, or no more. It cannot also hold.
		static void setSlide(StepState &step, bool slides);
		// Shifts the whole melody of a track; refused (returns false) when a note would leave SEQ_NOTE_MIN..SEQ_NOTE_MAX.
		bool transposeTrack(int trackIdx, int semitones);

		void writeSteps(PatternId id, const std::vector<DrawnStep> &drawn);
		void clearTrack(int trackIdx);
		void clearAll();

		// Back to the untouched state: no step on, every note at its track's default; for a whole scene, no sound either.
		void resetPattern(PatternId id);
		void resetScene(int scene);
		// The same by the hand of the artist: each track stays in the roll it was in.
		void clearPattern(PatternId id);
		void clearScene(int scene);

		// The roll a pattern is written in, and the one that a blank pattern opens in.
		RollKind rollOf(PatternId id) const;
		bool choseRoll(PatternId id) const { return phrases.get(id) != nullptr || isEdited(id); } // by a hand, a sound, or the pattern before it
		void lendRoll(PatternId id, RollKind kind);
		// Whether a scene differs from its untouched state (what the interface marks and a session saves).
		bool isEdited(int scene) const;
		bool isEdited(PatternId id) const;

	private:
		static void writePhraseXml(juce::XmlElement &parent, const Phrase &phrase);
		static Phrase readPhraseXml(const juce::XmlElement &phraseXml);
		void writeSceneXml(juce::XmlElement &parent, int scene, bool workAlone) const;
		void writeTrackXml(juce::XmlElement &parent, PatternId id) const;
		void readDraw(const juce::XmlElement &xml, PatternId id);
		void readTracksXml(const juce::XmlElement &parent, int scene);
		static void writeInstrumentsXml(juce::XmlElement &parent, const SceneSound &sound);
		static void readInstrumentsXml(const juce::XmlElement &sceneXml, const juce::XmlElement &soundXml, SceneSound &sound);
		static void writeSoundXml(juce::XmlElement &parent, const SceneSound &sound);
		static SceneSound readSoundXml(const juce::XmlElement &soundXml);
	};
}

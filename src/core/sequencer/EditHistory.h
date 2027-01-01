// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <vector>
#include <juce_audio_processors/juce_audio_processors.h>
#include "core/midi/MidiLearnManager.h"
#include "core/sequencer/PatternHold.h"
#include "models/sequencer/PatternInstrument.hpp"
#include "models/sequencer/SequenceEdit.hpp"

class GrmMonolithAudioProcessor;

namespace instrument
{
	// Per instance. Only explicit UI gestures enter the stack; host automation and MIDI playback stay out.
	class EditHistory final : private juce::AudioProcessorParameter::Listener
	{
	public:
		explicit EditHistory(GrmMonolithAudioProcessor &owner);
		~EditHistory() override;
		void invalidate() { resetRequested.store(true); }
		void captureMappings();
		void holdMappings(bool held) { mappingsHeld = held; } // while a hand pulls one: a single undo for the whole gesture
		void changeKey(int root, int scale);
		void beginSequence(int scene = -1);
		void endSequence(int series = 0); // the changes that have the same one, back to back, are undone together
		int newSeries() { return ++series; }
		unsigned sequenceVersion() const { return revision; }
		bool isBusy() const; // a hand is at work, or an undo
		void choosePreset(int program);
		// One step, however many parameters move. An instrument that was picked meanwhile is for the pattern in sight, its other patterns
		// keep theirs (PatternInstruments): those of these modules (one bit each) were picked whatever has changed.
		void changeSound(const std::function<void()> &change, unsigned picked = 0);
		void changeWholeSound(const std::function<void()> &change); // the same, for all the patterns of the scene
		// A sound that brings the rolls of its tracks with it: undone together.
		void changeSoundAndRolls(const std::function<void()> &change);
		void asOne(const std::function<void()> &changes); // several of the changes above, one step
		void beginSound(), endSound(); // the same around the gesture of a hand
		// While a sequence is changed: a pattern comes with its instrument.
		void bringInstrument(PatternId id, const PatternInstrument &instrument);
		void saved();
		bool move(bool redo);

	private:
		using Action = std::function<void(bool)>;
		struct Mappings
		{
			std::vector<MidiLink> knobs;
			MidiButtons::Links buttons;
			bool operator==(const Mappings &o) const { return knobs == o.knobs && buttons == o.buttons; }
		};
		// The sound before a change, and the patterns it was made on: they stay in sight meanwhile.
		struct Start
		{
			int scene = 0;
			SceneSound sound;
			SequencerData::ScenePatterns shown{};
			std::unique_ptr<PatternHold> hold;
		};
		void parameterValueChanged(int, float) override {}
		void parameterGestureChanged(int index, bool starting) override;
		void record(Action action);
		void checkSession();
		Mappings mappings() const;
		SequenceEdit grid(int scene) const;
		void restoreGrid(const SequenceEdit &target, const SequenceEdit &source, bool whole);
		void select(int scene);
		Start start(std::optional<int> held) const; // the track whose pattern stays in sight, or PatternHold::EVERY_TRACK
		void pick(const Start &before, SceneSound &after, unsigned modules);
		void close(unsigned picked, bool whole); // the change under way
		// Undoing: the knobs take a sound, as the patterns in sight have it; the instrument of one module comes back; one knob does.
		void wear(SceneSound state);
		void bringBack(const SceneSound &state, PatternId shown);
		void turn(const SceneSound &state, int index, PatternId shown);
		void lookAt(const SceneSound &state, PatternId shown); // unless the instrument is in sight
		void write(std::size_t index, float value);
		void tellDirty(const SceneSound &state);
		GrmMonolithAudioProcessor &processor;
		std::deque<Action> actions;
		std::vector<Action> *gathered = nullptr; // what is done meanwhile goes there (asOne)
		size_t cursor = 0;
		bool applying = false;
		std::atomic<bool> resetRequested{false};
		Mappings previousMappings;
		bool mappingsHeld = false;
		std::optional<SequenceEdit> sequence;
		std::shared_ptr<const SequenceEdit> seriesStart; // what the series under way gives back
		int lastSeries = 0, series = 0;
		unsigned revision = 0; // Message thread. In-place step edits keep the same pattern and phrase pointers.
		std::optional<PatternHold> hold; // of the patterns under the gesture
		std::optional<Start> sound;		 // before the change under way
		bool wholeScene = false;
		std::vector<std::optional<Start>> starts; // the same, for each knob in a hand
		std::map<juce::String, SceneSound> savedSounds;
	};
}

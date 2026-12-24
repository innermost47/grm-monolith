// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <deque>
#include <functional>
#include <map>
#include <optional>
#include <vector>
#include <juce_audio_processors/juce_audio_processors.h>
#include "core/MidiLearnManager.h"
#include "core/PatternHold.h"
#include "models/SequenceEdit.hpp"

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
		void beginSequence(int scene = -1);
		void endSequence();
		void choosePreset(int program);
		void changeSound(const std::function<void()> &change); // one step, however many parameters move
		void beginSound(), endSound(); // the same around the gesture of a hand
		void saved();
		bool move(bool redo);

	private:
		using Action = std::function<void(bool)>;
		using Mappings = std::vector<int>;
		void parameterValueChanged(int, float) override {}
		void parameterGestureChanged(int index, bool starting) override;
		void record(Action action);
		void checkSession();
		Mappings mappings() const;
		SequenceEdit grid(int scene) const;
		void restoreGrid(const SequenceEdit &target, const SequenceEdit &source, bool whole);
		void select(int scene);
		void applySound(const SceneSound &state, int only = -1);
		GrmMonolithAudioProcessor &processor;
		std::deque<Action> actions;
		size_t cursor = 0;
		bool applying = false;
		std::atomic<bool> resetRequested{false};
		Mappings previousMappings;
		std::optional<SequenceEdit> sequence;
		std::optional<PatternHold> hold; // of the patterns under the gesture
		std::optional<std::pair<int, SceneSound>> sound; // before the change under way, with its scene
		bool wholeScene = false;
		std::vector<std::optional<SceneSound>> starts;
		std::map<juce::String, SceneSound> savedSounds;
	};
}

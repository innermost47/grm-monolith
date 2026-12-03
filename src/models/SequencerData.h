// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include <memory>
#include <juce_core/juce_core.h>
#include "core/CoreConstants.hpp"
#include "models/ExciterType.hpp"
#include "models/TrackState.hpp"

namespace instrument
{
	// Lock-free sequencer state shared between the UI thread and the audio thread.
	// `isPlaying` and `bpm` drive the standalone application's own clock; inside a host the host's
	// transport is the master and `bpm` only mirrors its tempo for display.
	struct SequencerData
	{
		std::array<TrackState, SEQ_TRACKS> tracks;
		std::atomic<bool> isPlaying{false};
		std::atomic<float> bpm{120.0f};
		std::atomic<int> currentStep{-1};

		SequencerData();

		std::unique_ptr<juce::XmlElement> toXml() const;
		void fromXml(const juce::XmlElement &sequencerElement);

		// A track plays unless muted, or unless another track is soloed and it is not.
		bool isAudible(int trackIdx) const;

		// A step's gate cycles Off -> Note -> Slide -> Off.
		void cycleStep(int trackIdx, int stepIdx);
		// Shifts the whole melody of a track; refused (returns false) when a note would leave SEQ_NOTE_MIN..SEQ_NOTE_MAX.
		bool transposeTrack(int trackIdx, int semitones);

		void randomizeTrack(int trackIdx);
		void clearTrack(int trackIdx);
		void randomizeAll();
		void clearAll();
	};
}

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include <juce_core/juce_core.h>
#include "core/CoreConstants.hpp"
#include "models/ExciterType.hpp"
#include "models/TrackState.hpp"

namespace instrument
{
	// Lock-free sequencer state shared between the UI thread and the audio thread.
	struct SequencerData
	{
		std::array<TrackState, SEQ_TRACKS> tracks;
		std::atomic<bool> isPlaying{false};
		std::atomic<bool> syncToHost{true};
		std::atomic<float> bpm{120.0f};
		std::atomic<int> currentStep{-1};

		SequencerData();

		void saveToXml(juce::XmlElement &xml) const;
		void loadFromXml(const juce::XmlElement &xml);

		void randomizeTrack(int trackIdx);
		void clearTrack(int trackIdx);
		void randomizeAll();
		void clearAll();
	};
}

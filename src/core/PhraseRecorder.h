// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include <juce_audio_basics/juce_audio_basics.h>
#include "models/LfoTarget.hpp"
#include "models/PhraseTouch.hpp"

namespace instrument
{
	// Watches a module's knobs while its phrase plays, from the audio thread: whatever moves them (mouse, MIDI
	// controller, host) is stamped at its own place, before any smoothing, and handed to the interface without lock.
	class PhraseRecorder
	{
	public:
		using Knobs = std::array<std::array<const std::atomic<float> *, LfoRateBase>, SEQ_TRACKS>;
		explicit PhraseRecorder(const Knobs &parameters = {}) : knobs(parameters) {}

		// Interface: the track to record (-1: none), and what happened since the last call.
		void arm(int track);
		int armed() const { return wanted.load(std::memory_order_acquire); }
		bool pull(PhraseTouch &touch);

		// Audio thread.
		void watch(int track, double position, double song);
		void idle() { recording = -1; }
		void key(int note, float velocity);
		// Whether the knob is in the musician's hand: it is heard instead of its curve.
		bool touched(int track, int target) const
		{
			return track == recording && lastSong - moved[static_cast<std::size_t>(target)] <= PHRASE_TOUCH_QUARTERS;
		}

	private:
		void push(const PhraseTouch &touch);
		static constexpr int CAPACITY = 4096;
		Knobs knobs;
		std::atomic<int> wanted{-1};
		juce::AbstractFifo fifo{CAPACITY};
		std::array<PhraseTouch, CAPACITY> queue;
		int recording = -1;
		double lastPosition = 0.0, lastSong = 0.0;
		std::array<float, LfoRateBase> seen{};
		std::array<double, LfoRateBase> moved{};
	};
}

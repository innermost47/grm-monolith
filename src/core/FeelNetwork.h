// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include "core/FeelConstants.hpp"
#include "core/CoreConstants.hpp"
#include "models/FeelVoice.hpp"
#include "models/AttackTrace.hpp"

namespace instrument
{
	// The columns of the GRM response are solved once, off the audio thread.
	// Translation on the pitch circle and superposition give the live solution.
	class FeelNetwork
	{
	public:
		FeelNetwork();
		void reset();
		void excite(int key, float strength, double now);
		void hold(int key, unsigned mask, bool down, double now);
		void pedal(unsigned mask, bool down, bool all, double now);
		int resolve(int track, int written, unsigned playable, unsigned scale, double now, double memory);
		float breathe(int track, float strength, float ratio, double now, double memory, double contact);
		int last(int track) const { return voices[static_cast<std::size_t>(track)].pitch; }
		void impulse(double effort, bool written);
		void travel(double memory);
		double motion(double fraction) const;
		double relation(int key, int hand, int centre, unsigned occupied, unsigned chord) const;
		unsigned heldChord() const;
		double yield() const { return compliance; }
		double releaseShare() const { return recovery; }

	private:
		std::array<FeelVoice, SEQ_TRACKS> voices{};
		std::array<AttackMoment, MIDI_KEY_COUNT> notes{};
		std::array<unsigned, MIDI_KEY_COUNT> fingers{}, sustained{};
		unsigned pedals = 0;
		std::array<double, OCTAVE_SEMITONES> strain{};
		std::array<double, OCTAVE_SEMITONES> resonance{};
		double compliance = 0.0, recovery = 0.0;
		std::array<double, feel::SEGMENTS + 1> displacement{}, speed{};
		std::array<std::atomic<float>, feel::SEGMENTS + 1> shape{};
		double player = 0.0, score = 0.0;
		bool moving = false;
	};
}

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/feel/FeelMembrane.h"
#include "core/feel/FeelConstants.hpp"
#include "core/engine/CoreConstants.hpp"
#include "models/feel/FeelVoice.hpp"
#include "models/feel/AttackTrace.hpp"

namespace instrument
{
	// The columns of the GRM response are solved once, off the audio thread.
	// Translation on the pitch circle and superposition give the live solution.
	class FeelNetwork
	{
	public:
		FeelNetwork();
		void reset();
		void excite(int key, float strength, double now, unsigned tracks); // those it plays, one bit each
		void hold(int key, unsigned mask, bool down, double now);
		void pedal(unsigned mask, bool down, bool all, double now);
		int resolve(int track, unsigned own, int written, unsigned playable, unsigned scale, double now, double memory);
		int last(int track) const { return voices[static_cast<std::size_t>(track)].pitch; }
		void impulse(int listener, double force, int key, bool lift = false) { sheets[static_cast<std::size_t>(listener)].excite(force, key, lift); }
		// What a track plays moves the sheet of everybody else. own: the tracks of the same musician, this one included.
		void accent(int track, unsigned own, double force)
		{
			for (int t = 0; t <= SEQ_TRACKS; ++t)
				if (t == SEQ_TRACKS || (own >> t & 1u) == 0)
					sheets[static_cast<std::size_t>(t)].accent(track, force);
		}
		void travel(double memory)
		{
			for (auto &sheet : sheets)
				sheet.step(memory, compliance, recovery);
		}
		void forget(int track);
		const FeelMembrane &membrane(int listener = SEQ_TRACKS) const { return sheets[static_cast<std::size_t>(listener)]; }
		double relation(int key, int hand, int centre, unsigned occupied, unsigned chord) const;
		unsigned heldChord(unsigned but = 0) const; // but: the tracks whose own keys do not count
		double yield() const { return compliance; }
		double releaseShare() const { return recovery; }

	private:
		std::array<FeelVoice, SEQ_TRACKS> voices{};
		std::array<AttackMoment, MIDI_KEY_COUNT> notes{};
		std::array<unsigned, MIDI_KEY_COUNT> fingers{}, sustained{}, players{}; // players: the tracks that last struck each key
		unsigned pedals = 0;
		std::array<double, OCTAVE_SEMITONES> strain{};
		std::array<double, OCTAVE_SEMITONES> resonance{};
		double compliance = 0.0, recovery = 0.0;
		std::array<FeelMembrane, SEQ_TRACKS + 1> sheets; // what each track hears of the others, then the room, that hears everybody
	};
}

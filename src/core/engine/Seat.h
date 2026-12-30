// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <memory>
#include "core/engine/GlidingValue.h"
#include "core/modules/Instrument.h"
#include "models/modules/SeatPlan.hpp"
#include "models/engine/SpotSignals.hpp"

namespace instrument
{
	// A place no GRM module holds, with whoever sits there: which keys are down on it, and the sound of its set, each instrument at
	// its own level and from its own spot.
	class Seat
	{
	public:
		// Who holds a note: a key of the keyboard, the chords of its track, or the one line of that track. A note two of them hold
		// lasts as long as the last of them.
		enum class Player
		{
			Hand,
			Chords,
			Line,
			Feel
		};
		static constexpr int MOST_AHEAD = 64; // samples rendered at once

		void sit(std::shared_ptr<Instrument> instrument); // nullptr: it leaves. Never while the place is being rendered.
		bool taken() const { return who != nullptr; }
		bool sounds() const { return who != nullptr && !who->resting(); }
		void prepare(double sampleRate);
		void reset();
		// An instrument that is no longer in the set lets its notes go, and fades out.
		void configure(const SeatPlan &wanted);

		// Whether one of its instruments answers this key.
		bool hears(int key) const { return piecesOf(key) != 0; }
		void press(Player player, int key, double strength, const StepTouch &touch = {});
		void lift(Player player, int key, double strength = -1.0);
		// The line of its track: one note at a time. It slides to the next when the instrument can.
		void startLine(int key, double strength, const StepTouch &touch);
		void slideLine(int key, double strength, const StepTouch &touch);
		void endLine();
		void setPedal(double lift);
		void setHand(double HandControls::*control, double value);
		void setKeyPressure(int key, double amount);

		// `count` samples ahead of time, then each in its turn, once per sample.
		void render(const TransportState &transport, int count);
		void read(int place, double level, SpotSignals &out);
		double sounding() const; // that sample, all its instruments, before any level

	private:
		struct Held
		{
			int note = 0;
			unsigned pieces = 0; // one bit each, none: the key is up
		};
		static constexpr int PLAYERS = 4, NO_KEY = -1;
		Held &held(Player player, int key) { return keys[static_cast<std::size_t>(player)][static_cast<std::size_t>(key)]; }
		unsigned piecesOf(int key) const;
		bool heldByAnother(int note, int piece) const;
		void dismiss();
		void settle();

		std::shared_ptr<Instrument> who;
		SeatPlan plan;
		std::array<std::array<Held, MIDI_KEY_COUNT>, PLAYERS> keys{};
		int line = NO_KEY;
		HandControls hand;
		double sound[place::MOST_PIECES][MOST_AHEAD]{};
		int at = 0;
		bool silent = true; // over the samples rendered ahead
		struct Way // out of one instrument
		{
			GlidingValue level, left, right;
			double levelGoal = 0.0, leftGoal = 0.0, rightGoal = 0.0;
		};
		std::array<Way, place::MOST_PIECES> ways;
	};
}

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"

// The places of the instrument: each has its strip in the mixer, its spot in the room and, when keys play it, its share of the
// keyboard and its track. The GRM modules hold the first ones; another instrument may sit in any of the others.
namespace instrument::place
{
	constexpr int COUNT = SEQ_TRACKS + 4;
	constexpr int PLAYED = SEQ_TRACKS; // the first ones: keys and tracks play them. The others only listen to an audio input.
	constexpr int FRETS = NUM_MODULES, FIELDS = FRETS + 1, FIRST_INPUT = PLAYED;
	constexpr int SEATED = NUM_MODULES; // those that hold something in the application today, first to last
	constexpr unsigned EVERY = (1u << COUNT) - 1u;
	constexpr bool isModule(int place) { return place >= 0 && place < NUM_MODULES; }

	// A place may hold a set: several instruments, each standing where it wants in the room.
	constexpr int MOST_PIECES = 4;
	// Every spot sound can leave from. The first piece of a place has the number of that place; the others come after them all, so
	// that a room with nobody there does not count them.
	constexpr int SPOTS = COUNT + (PLAYED - NUM_MODULES) * (MOST_PIECES - 1);
	constexpr int pieces(int place) { return place >= FRETS && place < PLAYED ? MOST_PIECES : 1; }
	constexpr int spot(int place, int piece) { return piece == 0 ? place : COUNT + (place - FRETS) * (MOST_PIECES - 1) + piece - 1; }
	constexpr int placeOf(int spot) { return spot < COUNT ? spot : FRETS + (spot - COUNT) / (MOST_PIECES - 1); }
	static_assert(spot(PLAYED - 1, MOST_PIECES - 1) == SPOTS - 1 && placeOf(SPOTS - 1) == PLAYED - 1);

	// Of the settings of a set, after the prefix of its place: how many instruments it has, then those of each but the first.
	constexpr const char *PIECES_ID = "pieces", *PIECE_ID = "piece";
}

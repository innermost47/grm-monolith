// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/engine/CoreConstants.hpp"
#include "core/engine/Seat.h"
#include "models/modules/Model.hpp"
#include "models/modules/Players.hpp"
#include "models/sequencer/PatternId.hpp"
#include "models/sequencer/TransportState.hpp"

namespace instrument
{
	class AttackField;
	struct SequencerData;

	// What the instrument of each place may play, and with whom: read from the solved model, from the score and from what Feel hears. It
	// changes nothing and makes no sound. Audio thread.
	class TrackParts
	{
	public:
		using Seats = std::array<Seat, place::COUNT - NUM_MODULES>;
		TrackParts(const Model &solved, const Seats &others, const TransportState &clock) : model(solved), seats(others), transport(clock) {}
		void listen(const AttackField &field, const SequencerData *session) { feel = &field; score = session; }

		unsigned drones() const; // the modules that play by themselves, one bit each
		unsigned hearing(int note) const; // the places that this key plays, one bit each
		unsigned spoken(int note) const;  // those whose mouth this key moves: it is no note
		unsigned mouths() const;		  // those whose keys are a mouth
		unsigned sounding() const;		  // the places that have something to sound: a module switched off or an empty input is nobody
		bool hasBody(int place) const;
		bool acceptsStep(int i) const;
		// What a key does on a module: it plays its melody, or strikes the open strings beside it (chikari, tarab). A key under a
		// sitar's melody that has neither is silent, as on the keyboard.
		bool sings(int i, int note) const { return place::isModule(i) ? model.noteMaps[i].melodyKey(note) : seat(i).hears(note); }
		bool strikes(int i, int note) const { return place::isModule(i) && model.noteMaps[i].openKey(note); }
		bool pitched(int track, int key) const;
		bool fixed(int track) const; // a tanpura keeps its notes
		float strengthOf(int place, float velocity) const { return static_cast<float>(model.place(place).strengthOf(velocity)); } // of a key struck that hard
		const BodyModuleParams &body(int module) const { return model.modules[module]; }
		// The hand that plays what is written (LiveStrokes): how free it is.
		double loose(int module) const { return model.place(module).loose; }

		// With the others. The strokes that Feel adds to what is written: LiveStrokes.
		bool follows() const;				// somebody may
		bool entersNext(int module) const; // it was launched, it waits for its bar and has something to play
		bool isBlank(PatternId pattern) const;
		bool addsStrokes(int module) const; // it hears the others and has something written
		bool followsScore(int track) const; // it hears the others, and its pattern plays and is not locked
		bool canAnswer(int track) const;
		double openTo(int track) const; // how much of the rhythm of the others comes into its own (FeelMirror)
		Players musicians() const;
		unsigned handsOf(int module) const; // the modules of the same musician, itself included
		unsigned holdingDrones(unsigned droning) const; // the modules that hold a drone now, one bit each. droning: those that may by themselves

	private:
		const Seat &seat(int place) const { return seats[static_cast<std::size_t>(place - NUM_MODULES)]; }
		const Model &model;
		const Seats &seats;
		const TransportState &transport;
		const AttackField *feel = nullptr;
		const SequencerData *score = nullptr;
	};
}

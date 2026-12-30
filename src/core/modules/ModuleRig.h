// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/strings/sympathetic/ChikariStrings.h"
#include "core/strings/FreeStrings.h"
#include "core/piano/LidFilter.h"
#include "core/engine/QuietGate.h"
#include "core/strings/bridge/SharedBridge.h"
#include "core/strings/sympathetic/TarabStrings.h"
#include "models/bodies/BodyModuleParams.hpp"
#include "models/bodies/NoteMap.hpp"

namespace instrument
{
	// What a module has once, whatever the notes it plays: the bridge its strings share and the board under it, the strings of a
	// piano nobody plays, the wires under those of a sitar and the drones beside them.
	class ModuleRig
	{
	public:
		void prepare(double sampleRate);
		// `turnSeconds`: its strings become others. What it was goes on sounding while they fade, as long as that, then the new one
		// comes. `quiet`: at once, nothing sounds.
		void configure(const BodyModuleParams &module, const NoteMap &map, double sampleRate, double turnSeconds = 0.0, bool quiet = true);
		// Silences it all, without allocating.
		void reset(const BodyModuleParams &module, const NoteMap &map, double sampleRate);
		// Its pickups go at once where they are set.
		void settle(const BodyModuleParams &module, const NoteMap &map);
		void hearBody(const NoteMap &map) { bodyShare = map.listen; }
		void strike(int action, double strength); // of its open strings, see NoteMap::gesture

		// One sample of the bridge. follow() first, false when it has no board; then what stands on it, then exchange().
		bool follow(const BodyModuleParams &module, const NoteMap &map);
		void attach(ResonatorBank &strings, double grip); // 0 to 1, what is left of a string that fades
		void exchange(bool lifted);
		// Then what it radiates by itself, at the level of the module. When that runs away, it is silenced.
		double radiate(const BodyModuleParams &module, const NoteMap &map, double sampleRate, double gateGain);

		bool stands() const { return standing.board || standing.drones; } // something that may sound by itself
		bool resting() const { return gate.resting(); }
		// The share of a note its own pickup still sends: the board, the body or the wires may be all that is listened to.
		double noteShare(double gain) const { return gain * (1.0 - boardSolo) * (1.0 - tarabSolo) * (1.0 - bodyShare); }
		void shine(ModuleLight &light, const NoteMap &map) const;

		double left = 0.0, right = 0.0; // where it stands in the stereo field

	private:
		// What it is made of: anything else in it only slides from one value to another.
		struct Build
		{
			bool board = false, bodied = false, piano = false, wires = false, drones = false;
			bool operator==(const Build &o) const { return board == o.board && bodied == o.bodied && piano == o.piano && wires == o.wires && drones == o.drones; }
		};
		static Build of(const NoteMap &map) { return {map.board() != nullptr, map.bodied(), map.pianoKeys != nullptr, map.tarab.count > 0, map.chikari.enabled}; }
		void take(const BodyModuleParams &module, const NoteMap &map, double sampleRate, bool rings);
		void stillWires(const BodyModuleParams &module, const NoteMap &map);
		double loudnessOf(const BodyModuleParams &module, const NoteMap &map) const;
		void bringMicrophone(const BodyModuleParams &module, const NoteMap &map);
		void turn(const BodyModuleParams &module, const NoteMap &map);

		Build standing;
		bool turning = false;		  // it fades, another waits
		int untilTurned = 0, untilStill = 0; // samples left before the other one comes, before new wires replace some of its own
		double fading = 0.0;		  // of its level, in a sample
		double level = 1.0;			  // of what it sends, 1 but around a turn
		double loud = 1.0;			  // of what its board sends, in front of its microphone
		double softer = 1.0;		  // what sounds while that microphone moves, from one sample to the next: it is heard as before
		double sounding = 0.0;		  // how loud it has just been
		double keep = 0.0;			  // of that, after a sample
		double rate = 0.0;
		double panLeft = 0.0, panRight = 0.0;
		LidFilter lid;
		SharedBridge bridge;
		FreeStrings freeStrings;
		TarabStrings wires;
		ChikariStrings drones;
		QuietGate gate; // of all of them
		bool attached = false;
		double boardSolo = 0.0, tarabSolo = 0.0, tarabLevel = 0.0;
		double bodyShare = 0.0; // of what is heard, the share the body sends (BodyDesign::listen)
	};
}

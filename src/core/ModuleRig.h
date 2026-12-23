// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/ChikariStrings.h"
#include "core/FreeStrings.h"
#include "core/LidFilter.h"
#include "core/QuietGate.h"
#include "core/SharedBridge.h"
#include "core/TarabStrings.h"
#include "models/BodyModuleParams.hpp"
#include "models/NoteMap.hpp"

namespace instrument
{
	// What a module has once, whatever the notes it plays: the bridge its strings share and the board under it, the strings of a
	// piano nobody plays, the wires under those of a sitar and the drones beside them.
	class ModuleRig
	{
	public:
		void prepare(double sampleRate);
		void configure(const BodyModuleParams &module, const NoteMap &map, double sampleRate);
		// Silences it all, without allocating.
		void reset(const BodyModuleParams &module, const NoteMap &map, double sampleRate);
		// Its pickups go at once where they are set.
		void settle(const BodyModuleParams &module, const NoteMap &map);
		void hearBody(const NoteMap &map) { bodyShare = map.listen; }
		void strike(int action, double strength); // of its open strings, see NoteMap::gesture

		// One sample of the bridge. follow() first, false when it has no board; then what stands on it, then exchange().
		bool follow(const BodyModuleParams &module, const NoteMap &map);
		void attach(ResonatorBank &strings, bool piano);
		void exchange(bool piano, bool lifted);
		// Then what it radiates by itself, at the level of the module. When that runs away, it is silenced.
		double radiate(const BodyModuleParams &module, const NoteMap &map, double sampleRate, double gateGain);

		bool resting() const { return gate.resting(); }
		// The share of a note its own pickup still sends: the board, the body or the wires may be all that is listened to.
		double noteShare(double gain) const { return gain * (1.0 - boardSolo) * (1.0 - tarabSolo) * (1.0 - bodyShare); }
		void shine(ModuleLight &light, const NoteMap &map) const;

		double left = 0.0, right = 0.0; // where it stands in the stereo field

	private:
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

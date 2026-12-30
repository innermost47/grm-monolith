// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/strings/StringSet.hpp"
#include "models/strings/JawariProfile.hpp"
#include <optional>
#include <array>
#include "models/strings/MeendLaw.hpp"
#include "models/strings/MeendTiming.hpp"
#include "models/strings/PluckPlan.hpp"
#include "models/strings/TarabPlan.hpp"
#include "models/strings/ChikariPlan.hpp"
#include "core/engine/CoreConstants.hpp"
#include "models/bodies/BodyScale.hpp"
#include "models/piano/PianoString.hpp"
#include "core/bodies/BodyConstants.hpp"
#include "core/piano/PianoConstants.hpp"
#include "models/strings/SoundPath.hpp"
#include "models/piano/Soundboard.hpp"
#include "models/piano/WireLoss.hpp"

namespace instrument
{
	// The body a keytracked module plays on every semitone from NOTE_MAP_LOWEST_NOTE, solved by the GRM network
	// (NoteMapSolver) and read on the audio thread (NoteScaling). Inactive: the module plays its knobs as they are.
	struct NoteMap
	{
		BodyScale notes[NOTE_MAP_SIZE];
		MeendLaw meend[NOTE_MAP_SIZE]; // sitar only: the pull of each stopped note
		MeendTiming timing;
		PluckPlan finger;
		StringSet stringSet = GenericStrings;
		const PianoString *pianoKeys = nullptr; // shared immutable scale, owned by PianoScaleSolver
		const WireLoss *pianoLosses = nullptr;	// of each key of that scale, when its table does not say them (PianoLossSolver)
		std::array<float, piano::KEY_COUNT> pegs{}; // how far from its note each of them is tuned, log (BridgeTuning)
		const PianoString *hammers = nullptr;	// the same scale, for its hammers alone: they strike other strings
		const Soundboard *soundboard = nullptr;
		Soundboard body;	 // the one the module's maker built (BodySolver), empty for none
		double listen = 0.0; // see BodyDesign, for that body
		double microphone = body::MICROPHONE_GAIN; // of the one in front of it
		bool bodied() const { return body.count > 0; }
		const Soundboard *board() const { return bodied() ? &body : soundboard; } // what the bridge stands on, if it moves
		// Of a string whose own pickup has this gain, and of the strings on the same bridge.
		SoundPath path(double own) const { return {own * (1.0 - listen), listen * microphone, &body.response}; }
		std::optional<JawariProfile> jawari;
		TarabPlan tarab;
		ChikariPlan chikari;
		// Zero means normal melody routing. Other entries are canonical open-string gestures.
		std::array<unsigned char, MIDI_KEY_COUNT> gestures{};
		int gesture(int key) const { return key >= MIDI_NOTE_MIN && key <= MIDI_NOTE_MAX ? gestures[key] : 0; }
		int melodyFloor = MIDI_NOTE_MIN;
		bool openKey(int key) const { return gesture(key) != 0; }
		bool melodyKey(int key) const { return key >= melodyFloor && !openKey(key); }
		const double *damperWeights = nullptr;
		double lidCoefficient = 0.0, lidDepth = 0.0;
		double referenceF0 = 0.0; // Fundamental of the unmodulated body used by the solver.
		bool active = false;
	};
}

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstdint>
#include "core/room/RoomDesignCache.h"
#include "core/engine/TripleBuffer.hpp"
#include "models/scenes/Lineup.hpp"
#include "models/scenes/SceneModel.hpp"
#include "models/sequencer/SequencerData.h"
#include "models/modules/Settings.hpp"

namespace instrument
{
	// On the solver's thread, what will be heard from the next bar: the sound of the scene that a held key asks for
	// (SequencerData::requestedSound), or the scene that plays with the instruments of the patterns that were just chosen.
	// Solved before its first step, and published for SceneSoundSwitch.
	class SceneSoundSolver
	{
	public:
		SceneSoundSolver(const SequencerData &data, TripleBuffer<SceneModel> &output);

		// Solves what is awaited when it, its version or the sample rate changed since the last call;
		// returns true when a model was published.
		bool update(double sampleRate, RoomDesignCache *roomCache);

	private:
		struct Want
		{
			int scene = -1;
			std::uint32_t version = 0;
			Lineup lineup;
			double rate = 0.0;
			bool operator==(const Want &other) const { return scene == other.scene && version == other.version && lineup == other.lineup && rate == other.rate; }
		};
		bool isAsked() const; // for a scene whose sound is not in place yet
		bool solve(const Want &wanted, RoomDesignCache *roomCache);

		const SequencerData &data;
		TripleBuffer<SceneModel> &output;
		Settings settings;
		Want published, heard; // the last one sent; the last of what is heard already
	};
}

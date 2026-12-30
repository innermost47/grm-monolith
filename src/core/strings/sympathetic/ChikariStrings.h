// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/strings/bridge/SharedBridge.h"
#include "core/bodies/ResonatorBank.h"
#include "core/exciters/PluckExciter.h"
#include "models/bodies/NoteMap.hpp"
#include <memory>

namespace instrument
{
	class ChikariStrings
	{
	public:
		void configure(const BodyModuleParams &module, const NoteMap &map, double sampleRate, bool reset = false);
		// Whether one that rings gives way to another: a hand stills it first (`still`, sample by sample), then configure().
		bool replaces(const NoteMap &map) const;
		void still(const NoteMap &map, double left);
		void strike(int key, double velocity);
		void connect(SharedBridge &bridge);
		double tick();
		void shine(ModuleLight &light, const SoundPath &path) const;

	private:
		bool keeps(int row, const ChikariPlan &next) const;
		std::unique_ptr<ResonatorBank[]> bodies = std::make_unique<ResonatorBank[]>(chikari::COUNT);
		PluckExciter picks[chikari::COUNT];
		ExcitationContext contacts[chikari::COUNT];
		int delay[chikari::COUNT]{};
		ChikariPlan plan;
		double rate = 0.0;
	};
}

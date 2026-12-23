// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/SharedBridge.h"
#include "core/ResonatorBank.h"
#include "core/exciters/PluckExciter.h"
#include "models/NoteMap.hpp"
#include <memory>

namespace instrument
{
	class ChikariStrings
	{
	public:
		void configure(const BodyModuleParams &module, const NoteMap &map, double sampleRate, bool reset = false);
		void strike(int key, double velocity);
		void connect(SharedBridge &bridge);
		double tick();
		void shine(ModuleLight &light, const SoundPath &path) const;

	private:
		std::unique_ptr<ResonatorBank[]> bodies = std::make_unique<ResonatorBank[]>(chikari::COUNT);
		PluckExciter picks[chikari::COUNT];
		ExcitationContext contacts[chikari::COUNT];
		int delay[chikari::COUNT]{};
		ChikariPlan plan;
		double rate = 0.0;
	};
}

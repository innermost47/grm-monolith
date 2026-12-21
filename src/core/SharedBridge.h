// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/CoreConstants.hpp"
#include "core/ChikariConstants.hpp"
#include "core/FreeStrings.h"
#include "core/TarabStrings.h"
#include "models/Soundboard.hpp"

namespace instrument
{
	class ResonatorBank;

	// One mechanical junction per instrument. All ports are sampled before
	// any is updated, including when a sequenced note joins the keyboard.
	class SharedBridge
	{
	public:
		void configure(const Soundboard *design, double sampleRate);
		void reset();
		void connect(ResonatorBank &bank);
		void tick(FreeStrings *strings = nullptr, bool lifted = false, TarabStrings *tarab = nullptr);
		double energy() const;
		double pressure() const { return radiated; }

	private:
		const Soundboard *model = nullptr;
		double radiated = 0.0;
		double dt = 0.0, mobility = 0.0;
		double cosine[board::CAPACITY]{}, sine[board::CAPACITY]{};
		double displacement[board::CAPACITY]{}, velocity[board::CAPACITY]{};
		ResonatorBank *ports[VOICE_POOL_SIZE + 1 + chikari::COUNT]{};
		int count = 0;
	};
}

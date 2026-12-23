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
		// The same design with other numbers in it is a body being rebuilt while it rings: it rings on, its modes slide.
		void configure(const Soundboard *design, double sampleRate);
		void reset();
		void connect(ResonatorBank &bank);
		void tick(FreeStrings *strings = nullptr, bool lifted = false, TarabStrings *tarab = nullptr);
		double energy() const;
		double pressure() const { return radiated; }

	private:
		void tune(); // to the design
		void slide();
		const Soundboard *model = nullptr;
		int count = 0; // of the modes of the body
		double radiated = 0.0;
		double dt = 0.0, mobility = 0.0;
		double frequency[board::CAPACITY]{}, loss[board::CAPACITY]{};
		double port[board::CAPACITY]{}, gain[board::CAPACITY]{};
		double cosine[board::CAPACITY]{}, sine[board::CAPACITY]{};
		double displacement[board::CAPACITY]{}, velocity[board::CAPACITY]{};
		int sliding = 0; // samples left before the ports and the pressures reach the design's
		ResonatorBank *ports[RENDER_VOICES + chikari::COUNT]{};
		int connected = 0;
	};
}

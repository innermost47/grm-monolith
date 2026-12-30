// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"
#include "core/strings/sympathetic/ChikariConstants.hpp"
#include "core/strings/FreeStrings.h"
#include "core/strings/sympathetic/TarabStrings.h"
#include "models/piano/Soundboard.hpp"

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
		void land(); // at once where the design is: nothing sounds
		void reset();
		void soften(double by); // see ResonatorBank::soften
		void connect(ResonatorBank &bank);
		void tick(FreeStrings *strings = nullptr, bool lifted = false, TarabStrings *tarab = nullptr);
		double energy() const;
		double pressure() const { return radiated; }

	private:
		void tune(); // to the design
		void slide();
		const Soundboard *model = nullptr;
		int count = 0; // of the modes of the body, with those that are leaving
		double radiated = 0.0;
		double dt = 0.0, mobility = 0.0;
		double frequency[board::CAPACITY]{}, loss[board::CAPACITY]{};
		double port[board::CAPACITY]{}, gain[board::CAPACITY]{};
		double cosine[board::CAPACITY]{}, sine[board::CAPACITY]{};
		double cosineTo[board::CAPACITY]{}, sineTo[board::CAPACITY]{}; // where they slide
		double displacement[board::CAPACITY]{}, velocity[board::CAPACITY]{};
		int sliding = 0; // samples left before the modes, their ports and their pressures reach the design's
		ResonatorBank *ports[RENDER_VOICES + chikari::COUNT]{};
		int connected = 0;
	};
}

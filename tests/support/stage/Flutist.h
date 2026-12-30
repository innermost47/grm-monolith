// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/winds/FluteSpec.hpp"
#include "support/stage/HeldNote.h"

namespace grmtest
{
	// One flute of the list, made of its knobs, held on a note near the middle of it.
	class Flutist : public HeldNote
	{
	public:
		explicit Flutist(int made, int called = -1);
		using HeldNote::play;
		void play(double velocity = 0.7) { HeldNote::play(note(), velocity); }
		int note() const;
		double hz() const;
		int harmonic(const Sound &sound) const; // the strongest

	private:
		const instrument::FluteSpec &spec;
	};
}

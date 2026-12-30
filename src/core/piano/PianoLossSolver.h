// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/piano/PianoConstants.hpp"
#include "models/piano/WireGauge.hpp"
#include "models/piano/WireLoss.hpp"

namespace instrument
{
	// What the strings of a piano lose by themselves, for those that stand on a body or are made of another matter. On its own
	// table and in steel, a piano keeps the losses measured on one (PianoScaleSolver), where its support has its part.
	class PianoLossSolver
	{
	public:
		using Losses = std::array<WireLoss, piano::KEY_COUNT>;
		// Never on the audio thread, which reads them: they last as long as the plugin.
		static const Losses &of(int matter);
		// Another matter keeps the mass and the pull of the string: its core takes the diameter that asks for, under the same winding.
		static WireGauge gauge(int key, int matter);
	};
}

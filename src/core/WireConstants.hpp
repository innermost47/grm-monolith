// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument::wires
{
	// Issanchou, Bilbao, Le Carrou, Touze and Doare, "A modal-based approach to the nonlinear vibration of strings against a
	// unilateral obstacle", J. Sound Vib. 393 (2017), Eq. 12: the law of Valette and Cuesta. The last two are the ones they
	// identify on 36 partials of a steel string, up to 7.2 kHz (section 4.2). For the other metals they are an estimate.
	constexpr double AIR_VISCOSITY = 1.8e-5;		  // Pa.s
	constexpr double VISCOELASTIC_ANGLE = 4.5e-3;	  // rad
	constexpr double THERMOELASTIC_LOSS = 2.03e-4;	  // 1/Q, the same at every frequency
	// Of a nylon string that bends: about 0.04 on a range of them (Woodhouse, Euphonics, 7.2.2). Gut, silk, skin and polyester
	// borrow it: gut dies about as fast (same page), nobody has published the others.
	constexpr double NYLON_ANGLE = 0.04;
	// Wood that bends along its grain, the order of what the tables of BodyConstants lose; glass, an estimate.
	constexpr double WOOD_ANGLE = 0.02, GLASS_ANGLE = 1e-3;
}

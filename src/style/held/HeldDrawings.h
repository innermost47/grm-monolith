// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "../MusicianSketch.h"

// One drawing per instrument in the hands of a player, each in its own file: where the hands are, then the instrument.
namespace held
{
	struct Drawing
	{
		ui::HeldInstrument instrument;
		MusicianSketch::Hands (*hands)(const ui::MusicianPose &);
		void (*draw)(MusicianSketch::Brush &, const ui::MusicianPose &);
		bool overArms; // drawn over the sleeves rather than behind the hands
	};
	const Drawing *find(ui::HeldInstrument instrument);

	extern const Drawing longTube, sideFlute, endFlute, lute, fiddle, zither, drum, frameDrum, bell, bars, plate, shaker;
}

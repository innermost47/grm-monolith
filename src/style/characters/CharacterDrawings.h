// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "../MusicianSketch.h"

// One drawing per abstract character, each in its own file, on the sheet of MusicianSketch.
namespace character
{
	using Draw = void (*)(MusicianSketch::Brush &, const ui::MusicianPose &);
	void drawEnso(MusicianSketch::Brush &, const ui::MusicianPose &);
	void drawStones(MusicianSketch::Brush &, const ui::MusicianPose &);
	void drawReeds(MusicianSketch::Brush &, const ui::MusicianPose &);
	void drawLantern(MusicianSketch::Brush &, const ui::MusicianPose &);
}

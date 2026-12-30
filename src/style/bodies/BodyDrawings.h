// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "style/BodySketch.h"

// One drawing per kind of body, each in its own file. A new body adds its own and its line in BodySketch.cpp.
namespace bodies
{
	void drawString(BodySketch &s);
	void drawInstrument(BodySketch &s); // a string on a body somebody built
	void drawBar(BodySketch &s);
	void drawMembrane(BodySketch &s);
	void drawBell(BodySketch &s);
	void drawPlate(BodySketch &s);
	void drawTube(BodySketch &s);
	void drawMouth(BodySketch &s);
}

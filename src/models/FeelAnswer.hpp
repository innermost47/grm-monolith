// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "../light/PetalCurve.h"

// What a petal has to say now, before it glides there.
struct FeelAnswer
{
	instrument::light::PetalCurve outline;
	float place = 0.0f;	   // on it: 0 at its edge, 1 on its axis
	float presence = 0.0f; // how much of it is there: 0 when nothing sounds
	float stored = 0.0f;   // of an energy, what will hold it
	float body = 1.0f;	   // PetalLook::body
	bool awake = false;
};

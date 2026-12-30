// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument::touch
{
	// When a key plays a module: as it goes down, or as it comes back up (a harpsichord's jack, a hand leaving a skin).
	constexpr const char *TRIGGER_ID = "key_trigger";
	constexpr const char *TRIGGERS[] = {"On press", "On release"};

	// How heavy the keys of a module are, in %: at the heaviest, a key has to be struck so that its velocity squared is enough, at the
	// lightest its root is. What is written keeps its strength.
	constexpr const char *WEIGHT_ID = "key_weight";
	constexpr double WEIGHT_OCTAVES = 1.0;

	// A stroke played by a lifted key is held this long, then released like any note: its Damper decides whether it rings.
	constexpr double RELEASE_STROKE_SECONDS = 0.15;
	// What a keyboard that does not measure the speed of the lift sends (MIDI 1.0): the key then plays as it was struck.
	constexpr int UNMEASURED_VELOCITY = 64;

	// Aftertouch adds up to this share of the force to the exciters that drive a held note.
	constexpr double PRESSURE_FORCE = 1.0;
	constexpr double SMOOTHING_SECONDS = 0.02; // over the coarse steps of a pressure sensor
}

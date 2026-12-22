// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument::breath
{
	constexpr const char *PARAMETER = "breathing";
	constexpr const char *NAMES[] = {"Endless breath", "Runs out of breath", "Circular breathing"};
	// Shares of the vital capacity. Singers begin a phrase at 70 to 80 % (Thomasson & Sundberg, "Lung volume levels in
	// professional classical singing", Logopedics Phoniatrics Vocology 22, 1997).
	constexpr double FULL = 0.75;
	constexpr double CATCH = 0.5; // a breath caught in the middle of a note stops there (estimate)
	constexpr double ENOUGH = 0.3; // a new note does not wait for more air than that (estimate)
	constexpr double SUSTAINED = 0.35; // of the hardest breath, what a player can keep up (estimate)
	constexpr double GIVES_UP = 0.6; // of the pressure the note asks for: the player stops to breathe (estimate)
	constexpr double INTAKE = 1000.0; // Pa, how hard a hurried breath pulls (estimate)
	constexpr double REST_FLOW = 2e-3; // m^3/s, breathing in between two notes (estimate)
	constexpr double PUSH_SECONDS = 0.02; // for the chest to change its pressure (estimate)
}

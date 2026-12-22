// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument::breath
{
	constexpr const char *PARAMETER = "breathing";
	constexpr const char *NAMES[] = {"Endless breath", "Runs out of breath", "Circular breathing"};
	constexpr const char *SUNG_IN_TIME = "Breathes in time"; // what the last one is for a singer
	// Shares of the vital capacity. Singers begin a phrase at 70 to 80 % (Thomasson & Sundberg, "Lung volume levels in
	// professional classical singing", Logopedics Phoniatrics Vocology 22, 1997).
	constexpr double FULL = 0.75;
	constexpr double CATCH = 0.5; // a breath caught in the middle of a note stops there (estimate)
	constexpr double ENOUGH = 0.3; // a new note does not wait for more air than that (estimate)
	constexpr double SUSTAINED = 0.35; // of the hardest breath, what a player can keep up (estimate)
	constexpr double GIVES_UP = 0.6; // of the pressure the note asks for: the player stops to breathe (estimate)
	// How hard the diaphragm pulls, against its hardest: a sniff has only the time the cheeks give it. Estimates.
	constexpr double SNIFF_EFFORT = 1.0, INTAKE_EFFORT = 0.12, REST_EFFORT = 0.04;
	constexpr double DIAPHRAGM_SECONDS = 0.04; // for it to tighten (estimate)
	constexpr double GASP_FLOW = 3.5e-3, GASP_PULL = 1000.0; // m^3/s, what Pa draw through an open mouth (estimate)
	// Circular breathing: the cheeks blow what they hold while the nose draws. Their air is what a didgeridoo player
	// spends in one sniff (DIDJ-02); the rest are estimates.
	constexpr double SNIFF_UNDER = 0.5; // share of the vital capacity
	constexpr double CHEEKS = 7e-5; // m^3
	constexpr double CHEEK_PUSH = 0.7; // of the pressure of the note
	constexpr double REED_PRESSURE[] = {1500.0, 3000.0}, REED_FLOW[] = {1e-4, 2.5e-4}; // softest and loudest, estimates
	constexpr double LIP_WIDTH = 0.012; // m, of the opening that blows a flute (estimate)
	constexpr double EAR_DISTANCE = 0.3; // m, from the nose of someone who blows: it is nearer than the end of their pipe (estimate)
	constexpr double STILL = 1e-6; // m^3/s, a nose that draws no more
	constexpr double NOSE_SECONDS = 0.02; // for the air of a sniff to start and stop (estimate)
	constexpr double HABIT_SECONDS = 0.3; // over which players feel how much air they spend (estimate)
	constexpr double LEAST_FLOW = 1e-5; // m^3/s, lest a silence count as endless air
	constexpr double CHEEK_SECONDS = 0.3; // for the lungs to fill the cheeks again (estimate)
	constexpr double SPENT = 0.02; // of it too: less gone than that is not worth a breath
	constexpr double CLOSING_SECONDS = 0.1; // for a singer to be ready again when the bar begins
	constexpr double PUSH_SECONDS = 0.02; // for the chest to change its pressure (estimate)
}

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
	// How hard the diaphragm pulls, against its hardest: a sniff has only the time the cheeks give it, and so has a breath caught between two written notes. Estimates.
	constexpr double SNIFF_EFFORT = 0.4, INTAKE_EFFORT = 0.12, REST_EFFORT = 0.04, HARDEST = 0.5;
	constexpr double FELT = 100.0; // Pa, a pull from which singers learn how wide their way in is
	// Whoever plays keys tells nobody what comes next. A note is not left for a breath as soon as it has begun, but it may lose its
	// end, as when a phrase leaves no other room: up to a share of the one before, or that long. Short of air, players snatch some
	// from the end of every note that is let go. Estimates.
	constexpr double SETTLED = 0.4, SETTLED_SHARE = 0.6; // s
	constexpr double SHORT_OF_AIR = 0.35; // share of the vital capacity
	constexpr double WORTH = 0.15; // s, left of a note: less is no place for a breath in time, unless they are short of air (estimate)
	constexpr double PASSED_ON = 0.005; // s after a note is let go, for them to know whether they still hold another
	constexpr double LONGEST = 1.5; // s, a breath in that nothing waits for (estimate)
	constexpr double LONGEST_SNIFF = 0.45; // s: a sniff is short, under half a second in those that measure it (Benicio et al., PLoS ONE 16, 2021)
	constexpr double SHORTEST = 0.05; // s, even with an empty mouth
	constexpr double QUICKEST = 0.25; // s, a breath in that nothing hurries (estimate)
	constexpr double DEEPEST = 0.9; // share of the vital capacity a deep breath reaches (estimate)
	// How much the volume of breaths differs, over its mean, for 65 people at rest ("Variability of resting respiratory
	// drive and timing in healthy subjects", J. Applied Physiology 65, 1988).
	constexpr double DEPTH_VARIES = 0.33;
	constexpr double GASP_FLOW = 3.5e-3, GASP_PULL = 1000.0; // m^3/s, what Pa draw through an open mouth (estimate)
	// Circular breathing: the cheeks blow what they hold while the nose draws. All estimates.
	constexpr double SNIFF_UNDER = 0.5; // share of the vital capacity, the reserve they live on
	constexpr double CHEEK_PUSH = 0.7; // of the pressure of the note
	constexpr double REED_PRESSURE[] = {1500.0, 3000.0}, REED_FLOW[] = {1e-4, 2.5e-4}; // softest and loudest, estimates
	constexpr double LIP_WIDTH = 0.012; // m, of the opening that blows a flute (estimate)
	// Someone who buzzes: the glottis left ajar (Tarnopolsky et al., JASA 119, 2006, see it nearly shut), and the call sung
	// over the drone, its folds brought together as it grows, up to so many times the least breath that makes a voice.
	constexpr double LIP_PRESSURE[] = {800.0, 2000.0}, LIP_FLOW[] = {1.0e-4, 3.0e-4}; // softest and loudest drones, their figures 10 and 11
	constexpr double PLAYING_GLOTTIS = 2.5e-5; // m^2
	constexpr double SHOUTING_GAP = 3e-5; // m, half of what is left behind the folds (estimate)
	constexpr double SHOUT = 16.0; // (estimate)
	constexpr double SHOUTING_FLOW = 2.0; // how much more air the lips let through at the loudest, for the voice to pass (estimate)
	constexpr double TONGUE_SECONDS = 0.015, SHUT_OFF = 1e10; // for the tongue to shut the mouth off the throat; Pa.s/m^3
	// Somebody who waits: 1.78 s in, 2.17 s out (Shibata & Ohira 2026, in the notes), and half a litre of the five of a grown man each time.
	constexpr double REST_IN = 1.78, REST_OUT = 2.17, TIDE = 0.1;
	constexpr double NOTICED = 0.06; // s of silence before a player takes it for a rest (estimate)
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

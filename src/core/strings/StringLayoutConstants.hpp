// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/strings/sympathetic/ChikariConstants.hpp"
#include "core/strings/StringSetConstants.hpp"

// How the strings of an instrument lie on it, seen from the front with the neck up: where each crosses its bridge, and the neck
// at its far end, from the left end (-1) to the right one (1). Bass first. Sources and estimates: docs/STRING-BODIES.md.
namespace instrument::layout
{
	// Sitar: measured on a photograph ("Sitar3.jpg", Wikimedia Commons). The main string stands just right of the middle: all the
	// room beside it is left to pull it. The two upper strings of the rhythm end on pins of their own, along the neck.
	constexpr float SITAR_OVER[courses::SITAR_COUNT]{-0.46f, -0.25f, -0.02f, 0.26f}, SITAR_END[courses::SITAR_COUNT]{-0.61f, -0.44f, -0.24f, 0.06f};
	constexpr float DRONES_OVER[chikari::COUNT]{-0.65f, -0.77f, -0.84f}, DRONES_END[chikari::COUNT]{-0.78f, -0.94f, -0.94f};
	// Sympathetic strings, from the longest to the shortest: along their own small bridge, then along the neck, where each goes
	// through its hole (same photograph).
	constexpr float SYMPATHETIC_OVER[2]{0.20f, -0.80f}, SYMPATHETIC_END[2]{0.30f, -0.48f};
	// Tanpura ("Dsc01727du.jpg", Wikimedia Commons): the low Sa, thick and of bronze, at the left, then two Sa of steel and Pa, of
	// brass. The finger goes from right to left. At the neck: an estimate.
	constexpr float TANPURA_OVER[courses::TANPURA_COUNT]{-0.70f, 0.73f, 0.26f, -0.22f}, TANPURA_END[courses::TANPURA_COUNT]{-0.66f, 0.66f, 0.22f, -0.22f};
	// Sarod: an estimate, its rhythm strings standing at the left like those of a sitar.
	constexpr float SAROD_OVER[courses::SAROD_COUNT]{-0.38f, -0.04f, 0.30f, 0.64f}, SAROD_END[courses::SAROD_COUNT]{-0.45f, -0.08f, 0.29f, 0.66f};
	// The others spread their strings evenly over this share of the bridge and of the neck. Guitar: 11.8 mm between two strings
	// (Yamaha C40), of a saddle of 80 mm; 43 mm of a neck of 52 mm. The saddle, the neck of the guitar and the violin: estimates.
	constexpr float EVEN[StringSetCount][2]{{0.0f, 0.0f}, {0.74f, 0.83f}, {0.82f, 0.70f}, {0.90f, 0.90f}, {0.0f, 0.0f}, {0.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 0.0f}, {0.94f, 0.94f}};
	// D'Addario EJ45C, winding included, in inches: basses of nylon wound with silver-plated copper, trebles of nylon.
	constexpr double GUITAR_GAUGE_INCH[courses::GUITAR_COUNT]{0.044, 0.035, 0.028, 0.036, 0.0322, 0.028};
	constexpr int GUITAR_WOUND = 3;
	constexpr double INCH = 0.0254; // m
}

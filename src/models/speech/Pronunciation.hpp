// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <iterator>

namespace instrument
{
	// Paths between existing gestures, not labels for people. The score keeps the original sign and timing.
	struct Pronunciation
	{
		const char *id, *name, *from, *to, *help;
		const char *via = nullptr;
	};

	inline constexpr Pronunciation PRONUNCIATIONS[] = {
		{"voice_r_shape", "R Shape", "\xca\x81", "r", "From a narrow passage by the uvula through an open tongue tip to a tongue roll.", "\xc9\xb9"},
		{"voice_s_back", "S to Sh", "s", "\xca\x83", "Move the hiss back, from s towards sh."},
		{"voice_z_back", "Z to Zh", "z", "\xca\x92", "Move the voiced hiss back, from z towards the s in measure."},
		{"voice_t_teeth", "Dental T", "t", "t\xcc\xaa", "Bring the tongue to the teeth for t."},
		{"voice_d_teeth", "Dental D", "d", "d\xcc\xaa", "Bring the tongue to the teeth for d."},
		{"voice_n_teeth", "Dental N", "n", "n\xcc\xaa", "Bring the tongue to the teeth for n."},
		{"voice_e_close", "Close E", "\xc9\x9b", "e", "Close the open e, as in the two readings of lait."},
		{"voice_o_close", "Close O", "\xc9\x94", "o", "Close the open o while keeping the lips round."},
		{"voice_eu_close", "Close EU", "\xc5\x93", "\xc3\xb8", "Close the rounded vowel of peur towards the one in peu."},
		{"voice_a_back", "Back A", "a", "\xc9\x91", "Move the open a towards the back of the mouth."},
		{"voice_i_relax", "Relax I", "i", "\xc9\xaa", "From the vowel of fleece towards the one in kit."},
		{"voice_u_relax", "Relax U", "u", "\xca\x8a", "From the vowel of goose towards the one in foot."}};
	using PronunciationSettings = std::array<double, std::size(PRONUNCIATIONS)>;
}

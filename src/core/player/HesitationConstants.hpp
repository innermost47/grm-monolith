// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument::hesitation
{
	// How unsure the hand, the arm or the breath of a module is when it plays softly, in %. 0: a perfect one.
	constexpr const char *ID = "hesitation";
	constexpr double HUMAN = 40.0; // %, in the factory sounds (by ear, to be judged by the artist)

	// A muscle that hardly works holds its strength badly: over its mean, that strength varies more and more below a tenth of the
	// hardest it can (Moritz et al., "Discharge rate variability influences the variation in force fluctuations across the working
	// range of a hand muscle", J. Neurophysiology 93, 2005). So does a soft voice, in pitch and in strength (Brockmann-Bauser et al.,
	// 57 adults). Where that begins on the scale of a key, and how far it goes, are estimates.
	constexpr double PLACES = 96.0; // in a quarter note: a stroke written at the same one always falls the same
	constexpr double SURE = 0.5;	// of the hardest: from there on, the hand does what it means
	constexpr double STROKES = 0.8; // how much strokes differ (in log), at 100 % and for the softest of all
	constexpr double HELD = 0.45;	// the same for a strength that is held
	constexpr double FURTHEST = 2.0; // times that, at most
	constexpr double HOLDS_BACK = 1.25; // the same for what may lack: soft as it is, the note is never lost

	// What is held drifts within a second, and trembles a little on top, as any muscle does (8 to 12 Hz).
	constexpr double DRIFT_SECONDS = 0.25, LIMB_SECONDS = 0.04; // time constants (estimates)
	constexpr double TREMOR_HZ = 9.0, TREMOR = 0.25;	// share of it (estimate)
	constexpr double FIRMER = 0.3; // how far a breath that lets go too much pushes, against how far one that holds back does (estimate)
}

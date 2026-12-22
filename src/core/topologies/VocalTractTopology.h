// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/VocalConstants.hpp"
#include "core/topologies/Topology.h"

namespace instrument
{
	// Human vocal tract seen through its formants. Shape morphs the vowel a - e - i - o - u, size is the tract
	// length (see vocal::TRACT_LENGTHS). The pitch comes from the exciter (glottis), not the note.
	class VocalTractTopology final : public Topology
	{
	public:
		double fundamental(const BodyModuleParams &params) const override;
		double impedance(const BodyModuleParams &params) const override;
		double computeModes(const BodyModuleParams &params, double f0, ModeBuffer &modes) const override;
		bool hasDoublets() const override { return false; }
		bool followsNote() const override { return false; }

		static constexpr int VOWEL_COUNT = 5;
		static constexpr int FORMANT_COUNT = 5;
		static constexpr double REFERENCE_LENGTH = vocal::TRACT_LENGTHS[SingerMan];
		// A sung tract filters its formants one after the other, as Fant's all-pole tube: no hole between them, and
		// each upper formant as loud as the ones below let it be. The other sounds keep formants of equal weight.
		static bool chained(const BodyModuleParams &params);
		// Without the resonances above F5, the tube would lose the brightness they lend to the voice below them.
		static constexpr int CHAIN_COUNT = 8;
		static void chain(const BodyModuleParams &params, double out[CHAIN_COUNT]);
		static double chainWeight(const double (&formantHz)[CHAIN_COUNT], int k);
		static double bandwidthHz(double frequency);
		// Formant frequencies (Hz) of the vowel at `shape` for a tract of length `size`.
		static void formants(double shape, double size, double out[FORMANT_COUNT], int singer = SingerMan);
	};
}

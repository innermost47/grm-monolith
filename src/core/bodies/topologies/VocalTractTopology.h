// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/winds/VocalConstants.hpp"
#include "core/bodies/topologies/Topology.h"
#include "models/winds/AirwayModes.hpp"

namespace instrument
{
	// Human vocal tract: the air a mouth leaves between its organs (MouthGesture), size is the tract length (see
	// vocal::TRACT_LENGTHS). The pitch comes from the exciter (glottis), not the note.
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
		// A singer's voice goes through the airway measured on people (SingerAirways), driven by the flow of their glottis.
		static bool sung(const BodyModuleParams &params);
		static double outputGain(); // of a man's, for what sounds beside another body
		static double bandwidthHz(double frequency);
		// The mouth as it stands: the live one of a sounding voice, or the one its settings ask for.
		static AirwayModes airway(const BodyModuleParams &params, double note);
		// Formant frequencies (Hz) of the vowel at `shape` for a tract of length `size`.
		static void formants(double shape, double size, double out[FORMANT_COUNT], int singer = SingerMan);
	};
}

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"
#include "core/room/RoomGeometry.h"
#include "models/room/BandAbsorption.hpp"

namespace instrument
{
	// A room's acoustics at any frequency: Sabine's reverberation time with the walls' absorption per octave band
	// (interpolated in log frequency between the band centres, held beyond them) and the air's (ISO 9613-1).
	class RoomAcoustics
	{
	public:
		RoomAcoustics(const RoomGeometry &geometry, const BandAbsorption &absorption);

		double wallAbsorption(double frequency) const;
		double reverbTime(double frequency) const;
		double criticalDistance(double frequency) const;
		const RoomGeometry &geometry() const { return geom; }

	private:
		RoomGeometry geom;
		BandAbsorption alpha;
	};
}

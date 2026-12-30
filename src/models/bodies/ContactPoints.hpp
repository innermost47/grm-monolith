// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	// The body as felt at its contact points (along the pickup line) by something touching it during the coming
	// sample: where each point is now (m), where it will be without any new force (m), and how far one newton at
	// point h moves point g within the sample (compliance matrix, m/N, symmetric). The same for its drive point
	// (where the exciter acts), whose force is solved together with the contacts. Enough to solve the contacts
	// implicitly together with the body.
	struct ContactPoints
	{
		int count = 0;
		double displacement[SNARE_CONTACT_POINTS] = {};
		double freeDisplacement[SNARE_CONTACT_POINTS] = {};
		double compliance[SNARE_CONTACT_POINTS][SNARE_CONTACT_POINTS] = {};
		double driveFreeDisplacement = 0.0;
		double driveCompliance = 0.0;							 // m/N, the drive point on itself
		double driveContactCompliance[SNARE_CONTACT_POINTS] = {}; // m/N, between the drive point and each contact point
	};
}

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Duration of the contact between a striker (mallet, stick, hammer, beater) and a body.
	class ContactModel
	{
	public:
		// hardness 0 (soft felt) .. 1 (hard stick); velocity 0..1. Harder and faster strikes are shorter.
		static double contactTime(double hardness, double velocity);
	};
}

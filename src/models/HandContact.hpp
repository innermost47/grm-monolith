// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	struct HandContact
	{
		double mass = 0.0;	 // kg, carried by the blow
		double pads = 1.0;	 // fingertip pulps with the same flesh
		double radius = 0.0; // m, of a disc as large as the contact
		double grain = 0.0;	 // relative deviation of its force while it lands: the more it lands in pieces, the more
	};
}

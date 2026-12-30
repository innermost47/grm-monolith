// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// What of the hand meets the head.
	enum HandPart
	{
		HandNone, // a mallet: the Hardness knob alone
		HandFinger,		// a whole finger, straight
		HandTip,		// one fingertip, whipped by a loose finger
		HandFingertips, // four of them: a slap
		HandJoints,		// two joints of four fingers: a stroke between a slap and an open tone
		HandFingers,	// four fingers flat: an open tone
		HandPalm,
		HandPartCount
	};
}

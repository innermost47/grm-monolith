// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/speech/FeltBody.hpp"

namespace instrument
{
	// What is felt acts on the body, and the body on the voice. One number says it, from the calmest to fury: of all that a voice betrays, how stirred
	// its owner is comes through best, and whether that is joy or anger hardly does (Scherer, Speech Communication 40, 2003; Bachorowski 1999).
	class Feeling
	{
	public:
		static constexpr double PLAIN = 0.35; // neither calm nor stirred: the voice as it is without this
		static FeltBody of(double stirred);	  // 0 to 1
	};
}

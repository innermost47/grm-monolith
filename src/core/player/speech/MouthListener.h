// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/speech/MouthMove.hpp"

namespace instrument
{
	// Who follows what a mouth is asked by the keys of a module. Audio thread.
	class MouthListener
	{
	public:
		virtual ~MouthListener() = default;
		virtual void moved(int module, const MouthMove &move, int note) = 0; // note: where the voice is now, -1 when it is silent
	};
}

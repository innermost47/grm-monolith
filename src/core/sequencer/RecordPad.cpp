// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/sequencer/RecordPad.h"

namespace instrument
{
	void RecordPad::advance(bool triggers)
	{
		const auto hits = deck.take(midibutton::Record);
		holding = holding && take.isOn();
		if (triggers)
		{
			if (hits.count > 0 && hits.held && !take.isOn())
			{
				take.start();
				holding = true;
			}
			else if (holding && !hits.held)
				take.finish();
		}
		else if (hits.count % 2 != 0)
			take.isOn() ? take.finish() : take.start();
	}
}

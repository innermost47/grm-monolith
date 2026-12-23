// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The pattern bank (ticket P): 4 banks of 16 patterns named A1 to D16; copy, paste, clone and clear; the grid's
	// edits change the edited pattern only; a session keeps every edited pattern and the edited
	// pattern, and a session from before the bank is read into A1. In the patterns' MIDI mode a held key from C1
	// starts its pattern at the next bar line, the last one pressed first, and let go stops it at once; in the notes'
	// mode the edited pattern plays whatever the keys do. A pattern has as many bars as wanted: one is added, repeated or
	// removed without touching the others, and what is launched starts at the next bar, not at the end of the pattern.
	class PatternTest final : public TestCase
	{
	public:
		const char *name() const override { return "Pattern"; }
		bool run() override;
	};
}

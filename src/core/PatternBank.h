// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include "models/PatternSnapshot.hpp"
#include "models/SequencerData.h"

namespace instrument
{
	// The patterns as the interface handles them: where each lies (bank, slot, name), and copying one onto another.
	// Interface thread: every step is written atomically, the audio thread may play a pattern while it changes.
	class PatternBank
	{
	public:
		static int bankOf(int pattern) { return pattern / SEQ_PATTERNS_PER_BANK; }
		static int slotOf(int pattern) { return pattern % SEQ_PATTERNS_PER_BANK; }
		static int index(int bank, int slot) { return bank * SEQ_PATTERNS_PER_BANK + slot; }
		// "A1" to "D16".
		static std::string name(int pattern);

		static PatternSnapshot copy(const SequencerData &data, int pattern);
		static void paste(SequencerData &data, int pattern, const PatternSnapshot &snapshot);
		// Copies a pattern into the first untouched one after it in its bank (going round to the bank's start) and
		// returns it; -1 when every other pattern of the bank is in use.
		static int clone(SequencerData &data, int pattern);
	};
}

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/SequencerData.h"

namespace instrument
{
	// The bars of the edited pattern, which the sequencer shows page by page: one more, one again, one less. Every track has
	// the same ones. Interface thread; a bar is written before the pattern reaches it.
	class PatternPages
	{
	public:
		static bool canAdd(const SequencerData &data);
		static bool canRemove(const SequencerData &data) { return data.grid().barCount() > 1; }
		static int add(SequencerData &data);				// an empty one at the end; which it is
		static int repeat(SequencerData &data, int bar); // the same again, right after it; which it is
		static void remove(SequencerData &data, int bar);

	private:
		static void copy(SequencerData &data, int from, int to);
		static void empty(SequencerData &data, int bar);
	};
}

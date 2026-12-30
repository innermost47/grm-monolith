// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include "core/drums/DrumKit.h"

// A pad that is being set is heard again when its settings change, once the drum has been solved, and never faster than a hand
// strikes. Another sound or another drum is not a change of this pad: it stays silent.
class PadEcho
{
public:
	explicit PadEcho(const instrument::DrumKit &itsKit) : kit(itsKit) {}
	std::function<void(int pad)> onStrike;
	void follow(int pad); // as it is now
	void frame(double elapsedSeconds, bool heard);

private:
	const instrument::DrumKit &kit;
	int followed = -1;
	unsigned long long own = 0, others = 0; // what the pad and the rest were, last seen
	double settling = 0.0, since = 0.0; // s: until a change is heard, since the last one was
};

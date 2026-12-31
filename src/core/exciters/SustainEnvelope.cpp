// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/exciters/SustainEnvelope.h"
#include <algorithm>

namespace instrument
{
	void SustainEnvelope::start(double attackSeconds, double releaseSeconds, double sampleRate)
	{
		attackStep = 1.0 / std::max(1.0, attackSeconds * sampleRate);
		fadeIn(releaseSeconds, sampleRate);
		rising = true;
	}

	void SustainEnvelope::fadeIn(double releaseSeconds, double sampleRate)
	{
		releaseStep = 1.0 / std::max(1.0, releaseSeconds * sampleRate);
	}

	void SustainEnvelope::release()
	{
		rising = false;
	}

	void SustainEnvelope::stop()
	{
		rising = false;
		gain = 0.0;
	}

	double SustainEnvelope::next()
	{
		gain = rising ? std::min(1.0, gain + attackStep) : std::max(0.0, gain - releaseStep);
		return gain;
	}
}

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	// Each MIDI voice has its own envelope, so a new note cannot compress the tails of notes already ringing.
	class VoiceCompressor
	{
	public:
		void prepare(double sampleRate)
		{
			attack = 1.0 - std::exp(-1.0 / (OUTPUT_COMPRESSOR_ATTACK_SECONDS * sampleRate));
			release = 1.0 - std::exp(-1.0 / (OUTPUT_COMPRESSOR_RELEASE_SECONDS * sampleRate));
			reset();
		}

		void reset() { envelope = 0.0; }

		double gainFor(double left, double right)
		{
			const double level = std::max(std::abs(left), std::abs(right));
			envelope += (level > envelope ? attack : release) * (level - envelope);
			const double over = envelope / OUTPUT_COMPRESSOR_THRESHOLD;
			return over > 1.0 ? std::pow(over, 1.0 / OUTPUT_COMPRESSOR_RATIO - 1.0) : 1.0;
		}

	private:
		double attack = 0.0;
		double release = 0.0;
		double envelope = 0.0;
	};
}

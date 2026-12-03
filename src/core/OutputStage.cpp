// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/OutputStage.h"
#include <algorithm>
#include <cmath>
#include "core/CoreConstants.hpp"

namespace instrument
{
	void OutputStage::prepare(double sampleRate)
	{
		attack = 1.0 - std::exp(-1.0 / (OUTPUT_COMPRESSOR_ATTACK_SECONDS * sampleRate));
		release = 1.0 - std::exp(-1.0 / (OUTPUT_COMPRESSOR_RELEASE_SECONDS * sampleRate));
		dcCoefficient = std::exp(-2.0 * PI * OUTPUT_DC_CUTOFF_HZ / sampleRate);
		reset();
	}

	void OutputStage::reset()
	{
		envelope = 0.0;
		dcInput[0] = dcInput[1] = dcOutput[0] = dcOutput[1] = 0.0;
	}

	// Asymmetric soft curve (a biased tanh, as a single-ended triode stage): odd and even harmonics, with
	// unity gain and no offset at rest; the DC its asymmetry creates is removed afterwards.
	double OutputStage::saturate(double x) const
	{
		const double k = OUTPUT_TUBE_DRIVE;
		const double b = OUTPUT_TUBE_BIAS;
		const double slope = k * (1.0 - std::tanh(k * b) * std::tanh(k * b));
		return (std::tanh(k * (x + b)) - std::tanh(k * b)) / slope;
	}

	// Linear up to the knee, then bending smoothly (continuous slope) towards the ceiling it never reaches.
	double OutputStage::ceiling(double x)
	{
		const double magnitude = std::abs(x);
		if (magnitude <= OUTPUT_CEILING_KNEE)
			return x;
		const double room = OUTPUT_CEILING - OUTPUT_CEILING_KNEE;
		const double bent = OUTPUT_CEILING_KNEE + room * std::tanh((magnitude - OUTPUT_CEILING_KNEE) / room);
		return x < 0.0 ? -bent : bent;
	}

	void OutputStage::process(double inLeft, double inRight, double &outLeft, double &outRight)
	{
		// Program compressor: soft knee above the threshold, peak envelope with fast attack, slow release.
		const double level = std::max(std::abs(inLeft), std::abs(inRight));
		envelope += (level > envelope ? attack : release) * (level - envelope);
		const double over = envelope / OUTPUT_COMPRESSOR_THRESHOLD;
		const double gain = over > 1.0 ? std::pow(over, 1.0 / OUTPUT_COMPRESSOR_RATIO - 1.0) : 1.0;

		const double in[2] = {inLeft * gain, inRight * gain};
		double out[2];
		for (int ch = 0; ch < 2; ++ch)
		{
			const double warm = saturate(in[ch]);
			const double dc = warm - dcInput[ch] + dcCoefficient * dcOutput[ch];
			dcInput[ch] = warm;
			dcOutput[ch] = dc;
			out[ch] = ceiling(dc);
		}
		outLeft = out[0];
		outRight = out[1];
	}
}

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/room/RoomLossDesign.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include "core/room/absorption/AbsorptionFilter.h"
#include "core/room/absorption/AirAbsorption.h"
#include "core/room/GraphicEqualizerDesign.h"

namespace instrument
{
	namespace
	{
		constexpr double LOWEST_CHECKED_HZ = 10.0;
		constexpr double HIGHEST_CHECKED_SHARE_OF_NYQUIST = 0.99;
		constexpr double DECAY_DB = 60.0;
		constexpr double POWER_DB = 10.0;

		// Highest loop gain (dB) of a line over the audible range and up to Nyquist.
		double peakDb(double broadbandDb, double pole, const AbsorptionFilter::Sections &eq, double sampleRate)
		{
			const double top = HIGHEST_CHECKED_SHARE_OF_NYQUIST * 0.5 * sampleRate;
			double peak = -1e300;
			for (int k = 0; k < ROOM_STABILITY_CHECK_POINTS; ++k)
			{
				const double f = LOWEST_CHECKED_HZ * std::pow(top / LOWEST_CHECKED_HZ, static_cast<double>(k) / (ROOM_STABILITY_CHECK_POINTS - 1));
				peak = std::max(peak, broadbandDb + AbsorptionFilter::responseDb(pole, eq, f, sampleRate));
			}
			return peak;
		}

		// Pole of the one-pole low-pass whose magnitude at the high band is `dropDb` (< 0) below its unity DC gain:
		// (1 - p)^2 = r (1 - 2 p cos w + p^2), r the power ratio, solved for the root inside the unit circle.
		double lowpassPole(double dropDb, double sampleRate)
		{
			if (dropDb >= 0.0)
				return 0.0;
			const double r = std::pow(10.0, dropDb / POWER_DB);
			const double c = std::cos(2.0 * PI * ROOM_BAND_CENTRES_HZ[ROOM_LOWPASS_HIGH_BAND] / sampleRate);
			const double half = 1.0 - r * c;
			return (half - std::sqrt(half * half - (1.0 - r) * (1.0 - r))) / (1.0 - r);
		}

	}

	void RoomLossDesign::design(const RoomAcoustics &acoustics, double sampleRate, RoomConfig &room)
	{
		DesignTimes reverbTimes;
		reverbTimesOf(acoustics, reverbTimes);
		for (int i = 0; i < ROOM_LINES; ++i)
		{
			designDelay(reverbTimes, room.line_lens[i], sampleRate, ROOM_MAX_LOOP_GAIN_DB, room.loss[i]);
			designDelay(reverbTimes, room.decay_lens[i], sampleRate, ROOM_MAX_LOOP_GAIN_DB, room.decay_loss[i]);
		}
	}

	void RoomLossDesign::designAirPath(int lengthSamples, double sampleRate, LineLoss &out)
	{
		// The air alone in a room makes it reverberate for SABINE_CONSTANT / 4m (Sabine's formula without walls):
		// the same loss per metre, written as the time the equalizer design takes.
		DesignTimes airTimes;
		for (int k = 0; k < GraphicEqualizerDesign::DESIGN_POINTS; ++k)
			airTimes[k] = SABINE_CONSTANT / (4.0 * AirAbsorption::intensityCoefficient(GraphicEqualizerDesign::designFrequency(k)));
		designDelay(airTimes, lengthSamples, sampleRate, 0.0, out);
	}

	void RoomLossDesign::designAirTap(double metres, double sampleRate, double &gain, double &pole)
	{
		const double lowDb = AirAbsorption::decibelsPerMetre(ROOM_BAND_CENTRES_HZ[ROOM_LOWPASS_LOW_BAND]) * metres;
		const double highDb = AirAbsorption::decibelsPerMetre(ROOM_BAND_CENTRES_HZ[ROOM_LOWPASS_HIGH_BAND]) * metres;
		gain = std::pow(10.0, -lowDb / DB_PER_AMPLITUDE_DECADE);
		pole = lowpassPole(lowDb - highDb, sampleRate);
	}

	void RoomLossDesign::reverbTimesOf(const RoomAcoustics &acoustics, DesignTimes &out)
	{
		for (int k = 0; k < GraphicEqualizerDesign::DESIGN_POINTS; ++k)
			out[k] = acoustics.reverbTime(GraphicEqualizerDesign::designFrequency(k));
	}

	void RoomLossDesign::designLateFeed(const RoomAcoustics &acoustics, double sampleRate, LineLoss &out)
	{
		DesignTimes reverbTimes;
		reverbTimesOf(acoustics, reverbTimes);
		const double earlySeconds = ROOM_REFLECTION_ORDER * acoustics.geometry().meanFreePath() / SPEED_OF_SOUND;
		designDelay(reverbTimes, static_cast<int>(std::lround(earlySeconds * sampleRate)), sampleRate, 0.0, out);
	}

	void RoomLossDesign::designDelay(const DesignTimes &reverbTimes, int lengthSamples, double sampleRate, double ceilingDb, LineLoss &out)
	{
		constexpr int POINTS = GraphicEqualizerDesign::DESIGN_POINTS;
		const double passSeconds = lengthSamples / sampleRate;
		// The physical target at every design point, not an interpolation between centres.
		double target[POINTS];
		for (int k = 0; k < POINTS; ++k)
			target[k] = std::min(-DECAY_DB * passSeconds / reverbTimes[k], ceilingDb);

		// The low-pass takes the high-frequency slope (the air's, in f^2)...
		const double lowTime = reverbTimes[GraphicEqualizerDesign::bandPoint(ROOM_LOWPASS_LOW_BAND)];
		const double highTime = reverbTimes[GraphicEqualizerDesign::bandPoint(ROOM_LOWPASS_HIGH_BAND)];
		const double pole = lowpassPole(-DECAY_DB * passSeconds * (1.0 / highTime - 1.0 / lowTime), sampleRate);
		// ...the equalizer and the broadband gain what remains, fitted for the smallest relative T60 error.
		double residual[POINTS];
		for (int k = 0; k < POINTS; ++k)
			residual[k] = target[k] - AbsorptionFilter::lowpassDb(pole, GraphicEqualizerDesign::designFrequency(k), sampleRate);
		double broadbandDb = GraphicEqualizerDesign::designRelative(residual, target, sampleRate, out.eq);

		// The equalizer approximates its targets: lower the whole delay if it overshoots the ceiling anywhere.
		const double overshoot = peakDb(broadbandDb, pole, out.eq, sampleRate) - ceilingDb;
		if (overshoot > 0.0)
			broadbandDb -= overshoot;
		out.gain = std::pow(10.0, broadbandDb / DB_PER_AMPLITUDE_DECADE);
		out.pole = pole;
	}

	void RoomLossDesign::designDiffusers(const RoomAcoustics &acoustics, double sampleRate, RoomConfig &room)
	{
		double shortest = acoustics.reverbTime(ROOM_BAND_CENTRES_HZ[0]);
		for (double f : ROOM_BAND_CENTRES_HZ)
			shortest = std::min(shortest, acoustics.reverbTime(f));
		const double ringTime = ROOM_DIFFUSER_DECAY_SHARE * shortest;
		for (int d = 0; d < ROOM_DIFFUSERS; ++d)
		{
			const double limit = std::pow(10.0, -ROOM_RT60_DECADES * diffuserDelay(d, sampleRate) / (sampleRate * ringTime));
			room.diffuser_gain[d] = std::min(ROOM_DIFFUSER_GAINS[d], limit);
		}
	}

	int RoomLossDesign::diffuserDelay(int diffuser, double sampleRate)
	{
		return static_cast<int>(std::lround(ROOM_DIFFUSER_DELAYS[diffuser] * sampleRate / ROOM_DIFFUSER_REFERENCE_RATE));
	}
}

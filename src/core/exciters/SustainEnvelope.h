// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Linear attack / release gain of a sustained exciter (the player starting and stopping).
	class SustainEnvelope
	{
	public:
		void start(double attackSeconds, double releaseSeconds, double sampleRate);
		void release();
		void fadeIn(double releaseSeconds, double sampleRate); // from now on, also while it dies away
		void stop();
		double next();
		bool isReleasing() const { return !rising && gain < 1.0; }
		bool isActive() const { return gain > 0.0 || rising; }

	private:
		double gain = 0.0;
		double attackStep = 1.0;
		double releaseStep = 1.0;
		bool rising = false;
	};
}

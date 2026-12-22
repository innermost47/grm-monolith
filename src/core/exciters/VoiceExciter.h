// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <random>
#include "core/CoreConstants.hpp"
#include "core/exciters/Exciter.h"
#include "core/exciters/SungPitch.h"
#include "core/exciters/SustainEnvelope.h"

namespace instrument
{
	// Glottis: a small choir of Rosenberg glottal pulse trains at the note's pitch, each slightly detuned, with
	// vibrato, jitter and breath. Drives a vocal tract (formants) or any other body. Hardness goes from a
	// breathy to a pressed voice.
	class VoiceExciter final : public Exciter
	{
	public:
		VoiceExciter();
		void noteOn(const ExcitationContext &context) override;
		void noteOff() override { envelope.release(); }
		void update(const ExcitationContext &context) override;
		double next(const DrivePoint &point) override;
		bool isActive() const override { return envelope.isActive(); }
		void stop() override { envelope.stop(); }

		static double glottalFlow(double phase, double closing);

	private:
		double legacyPulse(double vibrato);
		double sungPulse();
		bool humanPitch() const { return plan.style == vocal::Choir || plan.style == vocal::Solo; }
		// What the ventricular folds let through of singer `v`'s flow, 0 to 1.
		double throatOpening(int v) const;
		void closeThroat(int v);
		SustainEnvelope envelope;
		VocalPlan plan;
		SungPitch pitch[CHOIR_VOICES];
		double jitterScale[CHOIR_VOICES] = {};
		double strength[CHOIR_VOICES] = {}; // of the pulse under way
		bool drivenByFlow = false;
		double flowKeep = 0.0, flowStep = 0.0, integrated = 0.0;
		double aspiration = 0.0;
		double squeeze = 0.0;			   // see vocal::THROAT_RELAXED
		bool skipped[CHOIR_VOICES] = {};   // kargyraa: the period between two closures
		double grain[CHOIR_VOICES] = {}; // of the closure under way
		std::minstd_rand grainRng{EXCITER_NOISE_SEED + 2};
		bool prime = true;
		double phase[CHOIR_VOICES] = {};
		double detune[CHOIR_VOICES] = {};
		double vibratoPhase = 0.0;
		double previousFlow = 0.0;
		double frequency = 110.0;
		double sampleRate = 48000.0;
		double closing = 0.16;
		double drive = 0.0;
		std::minstd_rand rng;
		std::minstd_rand airRng{EXCITER_NOISE_SEED};
		std::uniform_real_distribution<double> noise{-1.0, 1.0};
	};
}

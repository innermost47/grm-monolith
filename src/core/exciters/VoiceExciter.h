// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <random>
#include "core/CoreConstants.hpp"
#include "core/exciters/Exciter.h"
#include "core/exciters/SungPitch.h"
#include "core/exciters/SustainEnvelope.h"
#include "core/player/Player.h"

namespace instrument
{
	// One singer or a section, each a Player of their own. They give a vocal tract the flow of their
	// glottis, and any other body the pressure it would make. Hardness goes from a breathy to a pressed voice.
	// The Legacy style keeps the drawn pulses of 0.6.0.
	class VoiceExciter final : public Exciter
	{
	public:
		VoiceExciter();
		void noteOn(const ExcitationContext &context) override;
		void noteOff() override { envelope.release(); }
		void update(const ExcitationContext &context) override;
		double next(const DrivePoint &point) override;
		bool isActive() const override { return envelope.isActive(); }
		void stop() override
		{
			envelope.stop();
			present = false;
		}

		static double glottalFlow(double phase, double closing);

	private:
		double legacyPulse(double vibrato);
		double sing(double support);
		void gather();
		int section() const { return plan.style == vocal::Choir ? CHOIR_VOICES : 1; }
		SustainEnvelope envelope;
		VocalPlan plan;
		SungPitch pitch[CHOIR_VOICES];
		Player singers[CHOIR_VOICES];
		bool present = false; // the singers have come, and keep their breath from one note to the next
		int who = 0;
		bool drivenByFlow = false;
		double flowScale = 0.0;
		double phase[CHOIR_VOICES] = {};
		double detune[CHOIR_VOICES] = {};
		double vibratoPhase = 0.0;
		double previousFlow = 0.0;
		double frequency = 110.0;
		double sampleRate = 48000.0;
		double closing = 0.16;
		double drive = 0.0;
		std::minstd_rand rng;
		std::uniform_real_distribution<double> noise{-1.0, 1.0};
	};
}

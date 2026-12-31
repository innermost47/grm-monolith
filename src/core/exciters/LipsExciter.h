// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/exciters/Exciter.h"
#include "core/exciters/SustainEnvelope.h"
#include "core/player/Player.h"

namespace instrument
{
	// A player whose lips buzz on the body, an air column first of all: lungs, throat, mouth and lips work in real units
	// against the pressure and the flow of the bore. Another body is felt as a bore that would resist as much.
	class LipsExciter final : public Exciter
	{
	public:
		LipsExciter();
		void noteOn(const ExcitationContext &context) override;
		void noteOff() override
		{
			envelope.release();
			player.let();
		}
		void slur() override { player.slur(); }
		void update(const ExcitationContext &context) override;
		double next(const DrivePoint &point) override;
		void playedBy(Musician &who) override { player.share(who.chest(0)); }
		bool isActive() const override { return envelope.isActive(); }
		double nasalSound() const override { return player.sniff(); }
		bool sniffing() const override { return envelope.isActive() && player.chest().sniffing(); }
		void stop() override
		{
			envelope.stop();
			player.leave();
		}

	private:
		void attack(double sampleRate);
		SustainEnvelope envelope;
		Player player{EXCITER_NOISE_SEED + 6};
		double perVelocity = 0.0, perFlow = 0.0; // Pa for m/s of the body, N for m^3/s
		int held = 0; // samples, the tongue still on the lips
		bool toot = false, sniff = false;
	};
}

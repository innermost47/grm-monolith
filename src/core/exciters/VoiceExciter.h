// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <random>
#include "core/engine/CoreConstants.hpp"
#include "core/exciters/Exciter.h"
#include "core/exciters/SungPitch.h"
#include "core/exciters/SustainEnvelope.h"
#include "core/player/Player.h"
#include "core/player/speech/Speaker.h"
#include "core/player/speech/Utterance.h"

namespace instrument
{
	// One singer or a section, each a Player of their own. They give a vocal tract the flow of their
	// glottis, and any other body the pressure it would make. Hardness goes from a breathy to a pressed voice.
	// The Legacy style keeps the drawn pulses of 0.6.0. The Words style sings with a whole mouth, which says a syllable on each note: what is
	// heard then comes from its air, and the body only follows.
	class VoiceExciter final : public Exciter
	{
	public:
		VoiceExciter();
		void noteOn(const ExcitationContext &context) override;
		void noteOff() override;
		// The next syllable, on a breath that goes on. See Utterance.
		void utter(const Syllable &syllable, double lead);
		void thinkWith(OrganNetwork &shared) { network = &shared; }
		// Who says words now, nobody otherwise.
		const Speaker *speaker() const { return sounds() && plan.style == vocal::Words ? &mouth : nullptr; }
		void slur() override
		{
			for (auto &singer : singers)
				singer.slur();
		}
		void update(const ExcitationContext &context) override;
		double next(const DrivePoint &point) override;
		void playedBy(Musician &who) override
		{
			for (int v = 0; v < CHOIR_VOICES; ++v)
				singers[v].share(who.chest(v));
		}
		bool isActive() const override { return sounds(); }
		void stop() override
		{
			envelope.stop();
			still();
			for (auto &singer : singers)
				singer.leave();
		}

		// What leaves the mouth by the soft palate at the last sample, on the scale of next().
		double nasalFlow() const { return throughNose; }
		double nasalSound() const override { return fromNose; }
		bool sniffing() const override;
		bool drawsLines() const override { return plan.line.drawn && sounds(); }
		int singer() const override { return sounds() && plan.style != vocal::Legacy ? who : -1; }

		static double glottalFlow(double phase, double closing);

	private:
		double legacyPulse(double vibrato);
		double sing(double support);
		double speak(double support);
		void letGo();
		void gather();
		void goOn();
		double attackTime() const; // s
		double vibrato() const; // cents
		PitchLine drawn() const;
		bool sounds() const { return envelope.isActive() || settling > 0; }
		bool stirs() const; // the air of those who leave
		void still(); // no air moves any more
		int section() const { return plan.style == vocal::Choir ? CHOIR_VOICES : 1; }
		SustainEnvelope envelope;
		VocalPlan plan;
		SungPitch pitch[CHOIR_VOICES];
		Player singers[CHOIR_VOICES];
		Speaker mouth{EXCITER_NOISE_SEED + 5};
		Utterance utterance;
		OrganNetwork *network = nullptr;
		int shutting = 0; // samples, until the note is over and the breath with it: the end of a syllable is said first
		int who = 0;
		double late[CHOIR_VOICES] = {};		// s, before each begins: a section is never quite together
		double entering[CHOIR_VOICES] = {}; // how far into their attack each of them is
		double presence = 1.0; // of these singers, who end their breath before others take their place
		bool leaving = false, coming = false; // coming: the mouth is already theirs, not a sound yet
		bool drivenByFlow = false;
		double flowScale = 0.0, scaleBefore = 0.0; // before others took their place, 0 once theirs is known
		double throughNose = 0.0, fromNose = 0.0;
		double steady = 0.0, steadyNose = 0.0; // m^3/s, the slow part of both flows
		double noseFlow = 0.0;				   // m^3/s, the last one through the nose
		int settling = 0;					   // samples the air still moves for, once the breath has stopped
		double phase[CHOIR_VOICES] = {};
		double detune[CHOIR_VOICES] = {};
		double vibratoPhase = 0.0;
		double previousFlow = 0.0; // m^3/s, the last one, of all the singers
		double frequency = 110.0;
		double stretched[CHOIR_VOICES] = {110.0, 110.0, 110.0}; // Hz, what the folds of each are stretched for
		double large = 1.0; // of the folds now, on their way to the plan's
		double heavy = 0.5; // and their weight
		double firmness = 0.5; // how hard the note began
		double punch = 0.0; // what the belly still adds to the pressure of the note, over it
		double sampleRate = 48000.0;
		double closing = 0.16;
		double drive = 0.0;
		std::minstd_rand rng;
		std::uniform_real_distribution<double> noise{-1.0, 1.0};
		std::minstd_rand starts{EXCITER_NOISE_SEED + 4};
		std::normal_distribution<double> beat;
	};
}

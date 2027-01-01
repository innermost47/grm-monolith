// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <initializer_list>
#include "core/exciters/BowExciter.h"
#include "core/exciters/JetExciter.h"
#include "core/exciters/LipsExciter.h"
#include "core/exciters/PluckExciter.h"
#include "core/exciters/ReedExciter.h"
#include "core/exciters/ShakeExciter.h"
#include "core/exciters/StrikeExciter.h"
#include "core/exciters/VoiceExciter.h"
#include "models/bodies/ExcitationContext.hpp"

namespace instrument
{
	// One instance of every exciter for a module of a voice, preallocated: switching exciters never allocates.
	// Only the exciter of the latest note sounds; the others are stopped. The gain of a stroke is taken here: the body being linear,
	// what plays it meets it at its own scale and gives it that much more or less, and what rings from before stays as it is.
	class ExciterRack
	{
	public:
		void noteOn(int exciterType, const ExcitationContext &context);
		void noteOff();
		void slur();
		void update(const ExcitationContext &context);
		void stop();
		double next(const DrivePoint &point);
		// 0 for an exciter that touches the whole body at once.
		unsigned collisions() const { return current == &shake ? shake.collisions() : 0; }
		bool usesHammer() const { return current == &strike && strike.feels(); }
		bool pushingString() const { return current == &pluck && pluck.pushing(); }
		void retunePluck(const ExcitationContext &context) { pluck.retune(context); }
		void hammerOn(const ExcitationContext &context);
		// Those that feel how the body moves under them: a plectrum, a shaken hand and a pair of lungs do not.
		bool needsDrivePoint() const { return current == &bow || current == &jet || current == &lips || current == &reed || usesHammer(); }
		bool isActive() const;
		double strokeGain() const { return gain; } // of the latest one
		// See VoiceExciter, 0 for every other exciter.
		double nasalFlow() const { return current == &voice ? gain * voice.nasalFlow() : 0.0; }
		// See Exciter.
		double nasalSound() const { return current != nullptr ? gain * current->nasalSound() : 0.0; }
		void playedBy(Musician &who)
		{
			for (Exciter *one : std::initializer_list<Exciter *>{&jet, &reed, &lips, &voice})
				one->playedBy(who);
		}
		void thinkWith(OrganNetwork &shared) { voice.thinkWith(shared); }
		// See VoiceExciter.
		void utter(const Syllable &syllable, double lead)
		{
			if (current == &voice)
				voice.utter(syllable, lead);
		}
		const Speaker *speaker() const { return current == &voice ? voice.speaker() : nullptr; }
		bool drawsLines() const { return current != nullptr && current->drawsLines(); }
		int singer() const { return current != nullptr ? current->singer() : -1; }
		bool sniffing() const { return current != nullptr && current->sniffing(); }

	private:
		Exciter *select(int exciterType);

		StrikeExciter strike;
		StrikePulse finger;
		PluckExciter pluck;
		BowExciter bow;
		JetExciter jet;
		LipsExciter lips;
		ReedExciter reed;
		VoiceExciter voice;
		ShakeExciter shake;
		Exciter *current = nullptr;
		double gain = 1.0; // of the latest stroke, from the moment it lands
	};
}

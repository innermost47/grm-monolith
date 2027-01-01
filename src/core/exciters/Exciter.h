// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/player/Musician.h"
#include "models/bodies/DrivePoint.hpp"
#include "models/bodies/ExcitationContext.hpp"

namespace instrument
{
	// Something that sets a body into vibration. Forces are in newtons, applied at the body's excitation
	// point; self-sustained exciters (bow, jet, reed) read the body's velocity at that point (m/s).
	// Implementations never allocate and are sample-rate independent.
	class Exciter
	{
	public:
		virtual ~Exciter() = default;

		virtual void noteOn(const ExcitationContext &context) = 0;
		virtual void noteOff() {}
		virtual bool drawsLines() const { return false; } // it slides from note to note by itself
		virtual void slur() {} // the next note, tied to this one: the same stroke goes on
		// Control-rate update of the knobs (force, hardness) while the note lasts.
		virtual void update(const ExcitationContext &context) { (void)context; }
		virtual double next(const DrivePoint &point) = 0;
		virtual bool isActive() const = 0;
		virtual void stop() = 0;
		virtual double nasalSound() const { return 0.0; } // Pa, what the player's nose sends out
		virtual void playedBy(Musician &) {} // whose air it takes, where it is blown or sung
		virtual int singer() const { return -1; } // whose mouth it is while they sing: they end their breath before others who were asked for
		virtual bool sniffing() const { return false; } // a singer closes the mouth to breathe in by the nose
	};
}

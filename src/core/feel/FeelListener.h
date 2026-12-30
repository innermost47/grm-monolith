// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "core/engine/CoreConstants.hpp"
#include "core/feel/FeelConstants.hpp"
#include "core/feel/FeelFigure.h"
#include "models/feel/AttackTrace.hpp"

namespace instrument
{
	// What one accompanist remembers of the live gestures of the others. What he plays himself never reaches him. The room, that has no part, hears
	// everybody.
	class FeelListener
	{
	public:
		FeelListener() = default;
		void ignore(unsigned own) { others = ~own; } // the tracks that he plays himself, one bit each
		void reset() { *this = FeelListener(others, revision + 1); }

		// No track at all: the gesture comes from an audio input.
		bool hears(unsigned tracks) const { return tracks == 0 || (tracks & others) != 0; }

		// beat: where the song was; meant: where the hand put it (AttackField::delayed).
		void strike(double at, float strength, double beat, unsigned tracks, int key, double meant)
		{
			++revision;
			if (hand.start == at)
			{
				sources |= tracks;
				if (key >= 0 && (hand.key < 0 || key < hand.key))
					hand.key = key;
				hand.strength = std::max(hand.strength, strength);
			}
			else
			{
				sources = tracks;
				chord = 0;
				following = hand.start >= 0.0 && at - hand.start < feel::JOIN_GAP;
				hand = {at, -1.0, beat, strength, key};
			}
			call = hand;
			figure.add(meant, strength);
			lettingGo = false;
			if (key >= 0)
				chord |= 1u << (key % OCTAVE_SEMITONES);
		}

		// The first moment caught only the foot of the attack. It keeps its date and gains its real strength.
		void grow(double struck, float strength)
		{
			if (hand.start != struck)
				return;
			hand.strength = std::max(hand.strength, strength);
			figure.grow(strength);
			if (call.start == hand.start)
				call.strength = hand.strength;
		}

		// The last finger leaves: what the gesture stored comes back, as strong as it had time to be.
		bool unwind(double now, double response)
		{
			if (hand.start < 0.0 || now <= hand.start)
				return false;
			call = hand;
			call.start = now;
			call.strength *= static_cast<float>(-std::expm1(-(now - hand.start) / response));
			lettingGo = true;
			++revision;
			return true;
		}

		bool holds(unsigned held) const { return (held & others) != 0; }
		bool present(double now, double response, unsigned held) const { return hand.start >= 0.0 && (holds(held) || now - call.start < response); }
		const AttackMoment &last() const { return hand; }
		const AttackMoment &gesture() const { return call; }
		unsigned harmony() const { return chord; }
		unsigned players() const { return sources; }
		bool connected() const { return following; } // to the gesture before
		bool resolving() const { return lettingGo; }
		std::uint64_t stamp() const { return revision; }
		const FeelFigure &heard() const { return figure; } // since the song started
		// What the melodies that are written play meanwhile: it only says how much room they leave.
		void accompany(double beat, float strength) { melody.add(beat, strength); }
		const FeelFigure &written() const { return melody; }

	private:
		FeelListener(unsigned heard, std::uint64_t stamp) : others(heard), revision(stamp) {}
		unsigned others = ~0u;
		std::uint64_t revision = 0;
		AttackMoment hand, call;
		FeelFigure figure, melody;
		unsigned chord = 0, sources = 0;
		bool following = false, lettingGo = false;
	};
}

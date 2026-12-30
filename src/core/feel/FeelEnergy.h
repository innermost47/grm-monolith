// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <cmath>
#include "core/feel/FeelConstants.hpp"
#include "core/feel/answer/TimingConstants.hpp"
#include "models/feel/FeelManner.hpp"

namespace instrument
{
	// The energy of one accompanist. A small network of three elastic links: to where it was, to the phrase it hears, to its rest.
	// Their stiffness says who is listened to, and the solution at each step is where the tensions cancel out. What lasts is
	// stored, firm or soft, and only holds the energy on its own side of rest: after a long climb a plateau, then a slow way down; after a
	// burst in the middle of a long calm, a quick one.
	class FeelEnergy
	{
	public:
		// What several sources say together, weighted by how present each is.
		struct Call
		{
			double sum = 0.0, weight = 0.0, presence = 0.0, insistence = 0.0; // insistence: the presence, when nothing holds the energy
			void add(double push, double present, double insists)
			{
				sum += push * present;
				weight += present;
				presence = std::max(presence, present);
				insistence = std::max(insistence, insists);
			}
			double push() const { return weight > 0.0 ? sum / weight : 0.0; }
		};

		void reset(double rest = 0.0)
		{
			lift = calm = rest;
			stored = 0.0;
		}

		// live: hands and inputs. score: written parts, that only lead when nobody plays.
		void step(double dt, const Call &live, const Call &score, double rest, const FeelManner &manner)
		{
			const double home = std::clamp(rest + score.presence * score.push(), -feel::LIFT, feel::LIFT);
			const double behind = std::max(0.0, lift >= home ? stored : -stored);
			const double here = live.insistence + behind * (live.presence - live.insistence), alone = 1.0 - here;
			// What was built up does not collapse with the first soft notes.
			const double push = bounded(live.push()), weight = push < lift ? 1.0 - feel::HOLDING * std::max(0.0, stored) : 1.0;
			const double phrase = weight * here * dt / manner.reaction;
			const double slow = manner.afterglow / feel::REST_SHARE, quick = std::min(slow, feel::QUICK * manner.reaction);
			const double ease = alone * (1.0 - behind) * dt / (quick * std::pow(slow / quick, behind));
			lift = solve(lift, push, phrase, home, ease);
			calm += (lift - calm) * dt / (dt + timing::SLOW);
			stored += dt * here * (std::clamp((lift - home) / feel::FULL, -1.0, 1.0) - stored) / feel::WARMING;
			stored = std::copysign(std::max(0.0, std::abs(stored) - dt * alone / (feel::PLATEAU * manner.afterglow)), stored);
		}

		// Everybody leaves together on a frank accent: half of the way at once.
		void accent(double push)
		{
			if (push > lift + feel::ACCENT)
				lift += feel::SPRING * (bounded(push) - lift);
		}

		// Where the three tensions cancel out: the least squares of the network, in closed form.
		static double solve(double was, double phrase, double phraseStiffness, double rest, double restStiffness)
		{
			return (was + phraseStiffness * phrase + restStiffness * rest) / (1.0 + phraseStiffness + restStiffness);
		}

		double odds() const { return lift; }							   // 0: as written
		double level() const { return 0.5 + 0.5 * lift / feel::LIFT; } // the same, from 0 to 1
		double reserve() const { return std::abs(stored); } // 0 to 1
		double rising() const { return lift - calm; } // odds, below 0 as it falls

	private:
		static double bounded(double push) { return feel::LIFT * std::tanh(push / feel::LIFT); }
		double lift = 0.0, calm = 0.0, stored = 0.0; // calm: where it was lately; stored: -1 soft for long, 1 firm for long
	};
}

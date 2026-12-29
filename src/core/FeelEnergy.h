// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <cmath>
#include "core/FeelConstants.hpp"
#include "models/FeelManner.hpp"

namespace instrument
{
	// The energy of one accompanist. A small network of three elastic links: to where it was, to the phrase it hears, to its rest.
	// Their stiffness says who is listened to, and the solution at each step is where the tensions cancel out. What was played long
	// and firm is kept as momentum, which loosens the link to rest: a plateau, then a slow way down.
	class FeelEnergy
	{
	public:
		// What several sources say together, weighted by how present each is.
		struct Call
		{
			double sum = 0.0, weight = 0.0, presence = 0.0;
			void add(double push, double present)
			{
				sum += push * present;
				weight += present;
				presence = std::max(presence, present);
			}
			double push() const { return weight > 0.0 ? sum / weight : 0.0; }
		};

		void reset(double rest = 0.0)
		{
			lift = rest;
			momentum = 0.0;
		}

		// live: hands and inputs. score: written parts, that only lead when nobody plays.
		void step(double dt, const Call &live, const Call &score, double rest, const FeelManner &manner)
		{
			const double alone = 1.0 - live.presence;
			const double home = std::clamp(rest + score.presence * score.push(), -feel::LIFT, feel::LIFT);
			// What was built up does not collapse with the first soft notes.
			const double push = bounded(live.push()), weight = push < lift ? 1.0 - feel::HOLDING * momentum : 1.0;
			const double phrase = weight * live.presence * dt / manner.reaction;
			const double ease = alone * (1.0 - momentum) * dt * feel::REST_SHARE / manner.afterglow;
			lift = solve(lift, push, phrase, home, ease);
			momentum += dt * (live.presence * (std::min(1.0, level() / feel::FULL) - momentum) / feel::WARMING - alone / (feel::PLATEAU * manner.afterglow));
			momentum = std::max(0.0, momentum);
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
		double reserve() const { return momentum; }

	private:
		static double bounded(double push) { return feel::LIFT * std::tanh(push / feel::LIFT); }
		double lift = 0.0, momentum = 0.0;
	};
}

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/Embouchure.h"
#include <algorithm>
#include <cmath>
#include "core/player/FoldMuscles.h"
#include "core/player/LipAnatomy.hpp"
#include "core/player/VocalAnatomy.hpp"

namespace instrument
{
	namespace
	{
		constexpr int LIP_STEPS = 2;			  // per sample: the edges meet fast
		constexpr double SMALLEST_OPENING = 1e-9; // m^2
		constexpr double FIRST_APART = 1e-4;	  // m
		// The player's habits, all estimates: how fast the air is felt, how fast the lips press, how far, and when it begins.
		constexpr double FLOW_SECONDS = 0.03, PRESS_SECONDS = 0.08, PRESS_REACH = 8e-4, FURTHEST = 4e-3, PRESS_AFTER = 0.06, CLOSE_SECONDS = 0.02;
		// The ear listens to the bore: a period is only one if its pressure comes back that far.
		constexpr double DEAFNESS = 0.5, EAR = 0.1, WORST = 1.4, LISTEN_AFTER = 0.05;
		// Lips are held firmer than the note alone would ask, and tightened as a power of how flat it is. They never go slack:
		// slack lips leave the bore and buzz with the mouth.
		constexpr double FIRM = 2.6, ANSWER = 6.0, SLACKEST = 0.77 * FIRM, TIGHTEST = 2.0 * FIRM;
		constexpr double SLACKEST_HIGH = 0.489 * FIRM, TIGHTEST_HIGH = 1.95 * FIRM; // the same, reaching for a higher note
		constexpr double RINGING = 8.0; // how much longer lips ring once tightened that far
		// A P: the lips pressed together (m, for the largest ones; how fast; how much firmer), the cheeks swelling behind
		// them (against the breath of the note; m^3/Pa, how much they stretch) while the belly pushes, and the lips flung open,
		// then brought back to the note. The cheeks empty at once, the belly lets go slowly. All estimates: the loudest P asks
		// for 20 kPa, trumpet players reach 25 (Fletcher & Tarnopolsky 1999).
		constexpr double PINCH = 2e-3, PINCH_SECONDS = 0.008, PINCH_FIRMNESS = 4.0;
		constexpr double SWELL = 6.0, PUSH = 3.0, SWELL_SECONDS = 0.04, CHEEKS = 1e-8, LET_GO_SECONDS = 0.15;
		constexpr double FLUNG = 1e-3, OPEN_SECONDS = 0.01, OVERSHOOT = 1.5, FALL_SECONDS = 0.05, CALM = 0.1;
	}

	double Embouchure::sizeAt(double drone)
	{
		return std::clamp(anatomy::LIP_HOLD_HZ / std::max(drone, 1.0), anatomy::LIP_SMALLEST, anatomy::LIP_LARGEST);
	}

	void Embouchure::start(double sampleRate)
	{
		dt = 1.0 / sampleRate;
		mouth.reset();
		lips.reset();
		ear = Ear(DEAFNESS);
		hiss.reset();
		held = 0.0;
		tension = FIRM;
		taken = flow = speed = age = swollen = pushed = 0.0;
		before = 0.0; // lips together
		pinched = bursting = false;
	}

	void Embouchure::buzz(double hold, double large, double note, double through)
	{
		if (hold != held || large != size)
		{
			size = large;
			const auto &whole = anatomy::LIP;
			const FoldAnatomy lip{whole.length * size, whole.height * size, whole.mucosa * size, whole.ligament * size, whole.muscle * size};
			auto cushion = FoldMuscles::cushion(lip, hold, anatomy::LIP_LINK);
			// Flesh rubs as much tight as slack: tightened for a higher note, the same lips ring longer.
			const double tight = reachesHigher(hold, note) ? RINGING : 1.0;
			cushion.lowerDamping = anatomy::LIP_DAMPING / tight;
			cushion.upperDamping = anatomy::LIP_EDGE_DAMPING / tight;
			lips.hold(cushion);
			if (held == 0.0)
				apart = FIRST_APART * size;
			held = hold;
		}
		wanted = note;
		asked = through;
	}

	bool Embouchure::reachesHigher(double hold, double note) { return hold < 0.999 * note; }

	void Embouchure::shut(bool closed)
	{
		if (closed == pinched)
			return;
		pinched = closed;
		if (closed)
			before = apart;
		else
		{
			// The lips are flung open, and go back to the note they buzz.
			bursting = true;
			age = 0.0;
			ear.reset();
			tension = FIRM;
		}
	}

	double Embouchure::throatPressure()
	{
		const double free = mouth.pressure();
		return free - mouth.crossImpedance() * flow; // the lips have not answered yet: as they were a sample ago
	}

	double Embouchure::next(double breath, double throat, double beyond, double impedance)
	{
		const double area = lips.area() + SMALLEST_OPENING;
		if (pinched)
		{
			swollen += dt / SWELL_SECONDS * (SWELL - swollen);
			pushed += dt / SWELL_SECONDS * (PUSH - pushed);
		}
		else
			pushed -= dt / LET_GO_SECONDS * pushed;
		const double inside = breath * (1.0 + swollen + pushed) + mouth.sidePressure() + mouth.crossImpedance() * throat;
		// Bernoulli, and the mass of the air between the lips, with both airs answering this sample's flow at once.
		// That air keeps its speed, not its flow, while they close on it.
		const double inertia = anatomy::AIR_DENSITY * anatomy::LIP_CHANNEL * size / dt, mass = inertia / area;
		const double drop = inside - beyond + inertia * speed + hiss.next(speed * area, area, dt);
		const double load = mouth.sideImpedance() + impedance + mass, jet = 0.5 * anatomy::AIR_DENSITY / (area * area);
		flow = std::copysign((std::sqrt(load * load + 4.0 * jet * std::abs(drop)) - load) / (2.0 * jet), drop);
		speed = flow / area;
		mouth.advance(throat, flow);
		if (!pinched)
			swollen = std::max(0.0, swollen - dt * std::max(0.0, flow) / (CHEEKS * std::max(breath, 1.0)));

		const double behind = inside - mouth.sideImpedance() * flow, ahead = beyond + impedance * flow;
		lips.adduct(apart, 0.0);
		for (int i = 0; i < LIP_STEPS; ++i)
			lips.move(behind, ahead, pinched ? tension * PINCH_FIRMNESS : tension, dt / LIP_STEPS);

		if (pinched)
		{
			apart -= dt / PINCH_SECONDS * (apart + PINCH * size);
			return flow;
		}
		age += dt;
		const bool feeling = pushed < CALM; // under a push the lips go back to where the note had them: its air tells nothing
		if (bursting)
		{
			apart += dt / OPEN_SECONDS * (OVERSHOOT * FLUNG * size - apart);
			bursting = apart < FLUNG * size;
		}
		else if (age < PRESS_AFTER || !feeling)
			apart += dt / (feeling ? CLOSE_SECONDS : FALL_SECONDS) * (std::min(before, apart) - apart);
		taken += dt / FLOW_SECONDS * (flow - taken);
		if (feeling && age > PRESS_AFTER && asked > 0.0)
			apart = std::clamp(apart + dt / PRESS_SECONDS * PRESS_REACH * size * std::clamp((asked - taken) / asked, -1.0, 1.0),
				-FURTHEST * size, FURTHEST * size);
		if (const double ratio = ear.hear(beyond, wanted, dt); ratio > 0.0 && age > LISTEN_AFTER)
		{
			const bool high = reachesHigher(held, wanted);
			const double asking = std::clamp(FIRM * std::pow(std::clamp(ratio, 1.0 / WORST, WORST), ANSWER),
				high ? SLACKEST_HIGH : SLACKEST, high ? TIGHTEST_HIGH : TIGHTEST);
			tension *= std::pow(asking / tension, EAR);
		}
		return flow;
	}
}

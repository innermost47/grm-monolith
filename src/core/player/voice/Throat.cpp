// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/voice/Throat.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "core/player/Physiques.hpp"
#include "core/player/voice/FoldMuscles.h"
#include "core/player/voice/SingerAirways.h"
#include "core/player/voice/ThroatConstants.hpp"
#include "core/player/voice/VocalAnatomy.hpp"

namespace instrument
{
	namespace
	{
		using namespace throat;
		// Of a spring: how hard an edge is to the other. Soft, they sink into each other and stay shut longer. Three times a spring (Story & Titze
		// 1995) left the second harmonic 6 dB under that of people who speak; here it is near theirs, and the voice starts again after every consonant.
		constexpr double SOFT_CONTACT = 1.5;
		// Whoever speaks leaves the thyroarytenoid loose on low notes: soft and low, it gives way with the pitch (Titze, Luschei & Hirano, J. Voice 3,
		// 1989; how much, an estimate). As firm as in a full chest voice, two ways of beating lie there side by side, and after a consonant the folds
		// fall into the dull one, or take half a second to beat again.
		constexpr double SPOKEN_BODY = 0.12;
		// A voice that is pushed off its note comes back a tenth of a second later, and not all the way (Burnett et al., JASA 103, 1998): slower
		// than this ear is a singer's.
		constexpr double EAR_ATTACK = 0.25, EAR = 0.045;
		constexpr double UNEVEN = 0.05; // two folds as unlike as that beat out of step (Steinecke & Herzel 1995; where it begins here, an estimate)
		constexpr double GROWL_LOW = 0.7, GROWL_HIGH = 1.25; // whoever growls holds the folds where the muscles know the note is (estimate)
		constexpr double VOICED = 1.2e-4;  // m, half the gap behind: wider apart, there is no voice to correct, and the muscles keep what they had (estimate)
		constexpr double RIM_APART = 5e-3; // m, half of what lies between the aryepiglottic folds of a plain voice (estimate)
		constexpr double RIM_LENGTH = 1.1, RIM_HEIGHT = 0.8, RIM_DEPTH = 1.6; // of the ventricular folds: a thicker, shorter lip (estimates)
		constexpr double RIM_DAMPING = 0.1, RIM_TOP_DAMPING = 0.3, RIM_STRING = 0.6, RIM_RAGGED = 0.15; // estimates
		constexpr double EDDIES = 4000.0; // Hz: a jet as long as it is wide makes little noise above (estimate)
		constexpr double WET = 6.0;		  // how much louder a jet is that strikes flesh at once (estimate)
		constexpr double SOFT = 1.5;	  // cushions differ more than cords do (estimate)

		double loss(double opening) { return JET_LOSS * anatomy::AIR_DENSITY / (2.0 * opening * opening); }
	}

	void Throat::Curtain::draw(bool wanted, double nearer, double open)
	{
		goal = wanted ? nearer : open;
		if (wanted && !drawn)
			folds.reset();
		drawn = drawn || wanted;
	}

	void Throat::Curtain::slide(double moved, double open)
	{
		apart += moved * (goal - apart);
		drawn = drawn && (goal < open || apart < LET_GO * open);
	}

	void Throat::start(int person, double sampleRate)
	{
		who = std::clamp(person, 0, SINGER_COUNT - 1);
		dt = 1.0 / sampleRate;
		windpipe.reset();
		windpipe.tune(SingerAirways::get().lungs(who), sampleRate);
		folds.reset();
		ventricular = {};
		rim = {};
		ventricular.apart = ventricular.goal = APART;
		rim.apart = rim.goal = RIM_APART;
		rim.folds.ragged(RIM_RAGGED);
		held = {};
		fresh = true;
		for (auto *noise : {&hiss, &sigh, &rasp})
			noise->reset();
		aside = flow = scraped = 0.0;
		grip.reset();
		ready();
	}

	void Throat::ready()
	{
		tension = FIRST_TENSION;
		ear.reset();
	}

	void Throat::sing(const ThroatHold &hold)
	{
		const auto &body = physique::PEOPLE[who];
		if (hold.hz != held.hz || hold.size != held.size)
		{
			auto pulled = FoldMuscles::reach(body.folds.times(hold.size), hold.hz, SPOKEN_BODY);
			pulled.contact = SOFT_CONTACT;
			folds.hold(pulled);
		}
		folds.untwin(hold.unlike);
		ventricular.draw(hold.squeeze > 0.0, hold.squeezed, APART);
		if (hold.squeeze > 0.0)
		{
			ventricular.folds.hold(FoldMuscles::ventricular(body.ventricular, hold.squeeze * hold.hz));
			ventricular.folds.untwin(SOFT * hold.unlike); // the soft folds above are no twins either
		}
		// The aryepiglottic folds, drawn against the epiglottis: whoever growls makes them beat, heavy and loose, once for two, three or four of
		// the vocal folds, or in no order at all (Sakakibara et al. 2004; Eckers et al., DAGA 2009).
		rim.draw(hold.rim > 0.0, hold.rimmed, RIM_APART);
		if (hold.rim > 0.0 && (hold.rim != held.rim || hold.size != held.size))
		{
			auto lips = body.ventricular;
			lips.length *= RIM_LENGTH * hold.size;
			lips.height *= RIM_HEIGHT * hold.size;
			lips.mucosa *= RIM_DEPTH * hold.size;
			auto soft = FoldMuscles::ventricular(lips, hold.rim);
			// Thin skin over almost nothing: it dries of its swing late, and no two places of it are alike.
			soft.lowerDamping = RIM_DAMPING;
			soft.upperDamping = RIM_TOP_DAMPING;
			soft.contact = 1.0;
			const auto loosen = [](double &spring, double &string)
			{
				spring -= string * (1.0 - RIM_STRING);
				string *= RIM_STRING;
			};
			loosen(soft.lowerSpring, soft.lowerString);
			loosen(soft.upperSpring, soft.upperString);
			loosen(soft.bodySpring, soft.bodyString);
			rim.folds.hold(soft);
		}
		rim.folds.untwin(SOFT * hold.unlike);
		held = hold;
		if (fresh)
		{
			behind = std::max(0.0, hold.gap);
			opening = hold.leak;
			ventricular.apart = ventricular.goal;
			rim.apart = rim.goal;
		}
	}

	bool Throat::closed() const { return aside < CLOSED; }

	double Throat::threshold() const { return leastPressure(who, held.hz * held.size); }

	void Throat::listen(double wanted)
	{
		double ratio = ear.hear(folds.lowerPosition(), wanted, dt);
		if (ratio <= 0.0)
			return;
		const bool attack = ear.periods() < ATTACK_PERIODS;
		// In kargyraa every other puff is the same: throat singers hear their note through it, and tighten the vocal folds until they stand it,
		// or both pairs would slacken to one pace.
		const bool sings = ventricular.drawn && !rim.drawn && held.unlike < UNEVEN, growls = !sings && (ventricular.drawn || rim.drawn);
		if (growls) // the folds above beat once for two or three of these: whoever growls knows which note they are on, and trusts the muscles more than the ear
		{
			double nearest = 1.0;
			for (const double slower : {0.5, 2.0, 3.0})
				if (std::abs(std::log(ratio / slower)) < std::abs(std::log(ratio / nearest)))
					nearest = slower;
			ratio /= nearest;
		}
		if (ratio > (attack || sings ? 0.4 : 0.75) && ratio < (attack || sings ? 2.5 : 1.33))
			tension = std::clamp(tension * std::pow(ratio, attack ? EAR_ATTACK : EAR), TENSION_MIN, TENSION_MAX);
		else
			tension += 0.1 * (FIRST_TENSION - tension); // what is heard is no note: back to where the muscles know it is
		if (growls)
			tension = std::clamp(tension, GROWL_LOW, GROWL_HIGH);
	}

	double Throat::pass(double above, double impedance, double bend, double push, double nerve, bool inhaling)
	{
		const double moved = dt / ARYTENOID_SECONDS;
		aside += moved * ((inhaling ? 1.0 : 0.0) - aside);
		// Apart for a sound without voice, they only wait for the next one.
		const double share = held.gap < VOICED ? grip.hold(held.firm, folds.lowerPosition(), physique::PEOPLE[who].folds.length * held.size, dt) : grip.now();
		behind = std::max(0.0, behind + moved * ((held.gap < VOICED ? share : 1.0) * held.gap - behind)); // the cartilages take their time, and never cross
		opening += moved * (share * held.leak - opening);
		ventricular.slide(moved, APART);
		rim.slide(moved, RIM_APART);
		fresh = false;
		const double away = aside * WIDE_OPEN * physique::PEOPLE[who].folds.length * held.size;
		folds.adduct(0.0, behind + away);
		const double slit = std::max(folds.area(), SMALLEST_OPENING), area = slit + opening;
		const double under = push - anatomy::LUNG_RESISTANCE * flow - windpipe.pressure();

		// Both tubes answer this sample's flow at once: solve Bernoulli with their impedance. The air goes by two ways, between the folds
		// and between the cartilages: each hisses by itself.
		double first = 1.0, second = 1.0, upper = 0.0, outer = 0.0;
		if (ventricular.drawn)
		{
			ventricular.folds.adduct(ventricular.apart, away);
			first = std::max(ventricular.folds.area(), SMALLEST_LEAK);
			upper = loss(first);
		}
		if (rim.drawn)
		{
			rim.folds.adduct(rim.apart, away);
			second = std::max(rim.folds.area(), SMALLEST_LEAK);
			outer = loss(second);
		}
		const double fastest = std::sqrt(2.0 * std::abs(under - above) / anatomy::AIR_DENSITY); // a jet is no faster than what pushes it
		const double speed = std::min(std::abs(flow) / area, fastest);
		double noise = (hiss.next(speed * slit, slit, dt) * slit + sigh.next(speed * opening, std::max(opening, SMALLEST_OPENING), dt) * opening) / area;
		if (ventricular.drawn || rim.drawn) // what it strikes is right there: the epiglottis, the cartilages
			noise += WET * rasp.next(std::min(std::abs(flow), fastest * std::min(first, second)), std::min(first, second), dt);
		const double eddies = 2.0 * PI * EDDIES * dt;
		scraped += eddies / (1.0 + eddies) * (noise - scraped);
		const double drop = under - above + scraped, load = impedance + windpipe.impedance();
		const double jet = loss(area) + upper + outer; // one jet after the other
		flow = std::copysign((std::sqrt(load * load + 4.0 * jet * std::abs(drop)) - load) / (2.0 * jet), drop);
		windpipe.advance(flow);

		const double stretch = tension * bend * nerve, step = dt / FOLD_STEPS, squared = flow * std::abs(flow);
		const double before = under - windpipe.impedance() * flow, beyond = above + impedance * flow, middle = beyond + outer * squared, between = middle + upper * squared;
		folds.move(before, between, stretch * stretch, step, FOLD_STEPS);
		if (ventricular.drawn)
			ventricular.folds.move(between, middle, bend * bend, step, FOLD_STEPS);
		if (rim.drawn)
			rim.folds.move(middle, beyond, 1.0, step, FOLD_STEPS);
		if (aside < SINGING && push != 0.0 && behind < VOICED)
			listen(held.hz * bend);
		return flow;
	}
}

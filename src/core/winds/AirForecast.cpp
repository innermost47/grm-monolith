// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/winds/AirForecast.h"
#include <algorithm>
#include <cmath>
#include <memory>
#include "core/engine/CoreConstants.hpp"
#include "core/gestures/GestureTargets.h"
#include "core/player/Lungs.h"
#include "core/player/Musician.h"
#include "core/player/Physiques.hpp"
#include "core/tuning/Tuning.h"
#include "core/winds/Flutes.h"
#include "core/winds/Reeds.h"
#include "models/bodies/ExcitationContext.hpp"

namespace instrument
{
	bool AirForecast::knows(const BodyModuleParams &sound) { return Flutes::is(sound) || Reeds::is(sound); }

	AirForecast::AirForecast(const Phrase &music, const BodyModuleParams &sound, double bar, double seconds)
		: phrase(music), params(sound), barQuarters(bar), secondsPerQuarter(seconds)
	{
		for (int lane = NOTE_LANE + 1; lane < PHRASE_LANES; ++lane)
			moved |= lane != BREATH_LANE && !phrase.curve(lane).empty();
	}

	BodyModuleParams AirForecast::soundAt(double position) const
	{
		auto heard = params;
		GestureFrame frame;
		for (int lane = NOTE_LANE + 1; lane < PHRASE_LANES; ++lane)
			if (const auto &curve = phrase.curve(lane); lane != BREATH_LANE && !curve.empty())
				frame.set(lane, Phrase::valueAt(curve, position, GestureTargets::isSwitch(lane)));
		GestureTargets::apply(frame, heard);
		return heard;
	}

	AirAsked AirForecast::asked(const PhraseNote &note, double position, const BodyModuleParams &heard) const
	{
		HandControls hand;
		if (const auto &breath = phrase.curve(BREATH_LANE); !breath.empty())
			hand.blown = Phrase::valueAt(breath, position, false);
		const double velocity = std::clamp(static_cast<double>(note.velocity), 0.0, 1.0);
		if (!Flutes::is(heard))
			return Reeds::air(Reeds::effort(heard, hand, ExcitationContext::effortOf(heard.force, velocity), velocity));
		const double key = Tuning::noteFrequency(note.note + note.offset(position));
		const double hz = (Flutes::natural(heard) ? Flutes::harmonic(heard, key) * Flutes::ownNote(heard) : key) * std::exp2((heard.pitchOffset + heard.bend) / SEMITONES_PER_OCTAVE);
		const double hardness = std::clamp(heard.hardness, 0.0, 1.0) * (note.contact >= 0.0f ? note.contact : std::pow(velocity, MIDI_VELOCITY_HARDNESS_CURVE));
		return Flutes::air(heard.jet, Flutes::jetSpeed(heard.jet, hz, Flutes::periods(hardness)), Flutes::push(heard, hand, velocity), Flutes::opening(heard, hand, velocity), velocity);
	}

	template <class Each>
	void AirForecast::play(double until, Each each) const
	{
		const int person = std::clamp(params.singer, 0, SINGER_COUNT - 1);
		const double capacity = physique::PEOPLE[person].vitalCapacity, step = 1.0 / RATE, quarters = step / secondsPerQuarter;
		const double tail = params.exciter == ExciterReed ? REED_RELEASE_SECONDS : JET_RELEASE_SECONDS; // the breath of a note that has just ended
		const auto musician = std::make_unique<Musician>();
		musician->arrive();
		musician->live(0.0, person, true, false);
		auto &chest = musician->chest(0);
		Lungs lungs(static_cast<unsigned>(person));
		lungs.share(&chest);
		lungs.setHabit(params.breathing, true);

		PhraseNote held; // the last one blown
		bool blowing = false;
		double ending = 0.0; // s, of the breath of a note that is over
		AirAsked air;
		int look = 0;
		for (long i = 0;; ++i)
		{
			const double elapsed = i * quarters;
			if (elapsed >= until)
				return;
			const double position = phrase.fold(elapsed);
			const auto *note = position < 0.0 || phrase.breathesIn(position) ? nullptr : phrase.noteAt(position);
			const bool begins = note != nullptr && !(blowing && note->start == held.start && note->note == held.note);
			if (begins)
			{
				if (blowing && !phrase.together()) // the fingers slide under one breath
					lungs.hurry();
				else
					lungs.fill(person, breath::FULL, RATE);
				held = *note;
			}
			if (note == nullptr && blowing)
				lungs.let();
			if (note != nullptr)
				ending = tail;
			else
				ending -= step;
			blowing = note != nullptr;
			if (begins || (blowing && look <= 0))
			{
				look = LOOK;
				air = asked(*note, position, moved ? soundAt(position) : params);
				lungs.count({barQuarters * secondsPerQuarter, elapsed / barQuarters, barQuarters, -1.0});
			}
			--look;
			if (ending > 0.0)
			{
				lungs.aim(air.pressure);
				lungs.give(air);
			}
			else
				lungs.rest();
			musician->live(step, person, true, false, note != nullptr || position < 0.0 ? -1.0 : phrase.untilNote(position) * secondsPerQuarter);
			if (!each(elapsed, chest.volume / capacity, blowing && lungs.inhaling() && !lungs.sniffing()))
				return;
		}
	}

	AirLine AirForecast::read() const
	{
		AirLine line;
		line.endless = params.breathing == EndlessBreath;
		if (line.endless || !(secondsPerQuarter > 0.0))
			return line;
		line.step = LOOK / RATE / secondsPerQuarter;
		line.turned = phrase.loopStart;
		const double seam = phrase.looping() ? phrase.loopEnd : phrase.length;
		int count = 0;
		bool was = false;
		play(phrase.looping() ? secondTurn() : seam, [&](double elapsed, double air, bool gasping)
		{
			const bool second = elapsed >= seam;
			const double position = second ? elapsed - seam + phrase.loopStart : elapsed;
			auto &trace = second ? line.again : line.first;
			while (trace.size() * line.step <= position - (second ? line.turned : 0.0))
				trace.push_back(static_cast<float>(air));
			auto &gasps = second ? line.gaspsAgain : line.gasps;
			if (gasping && (!was || gasps.empty()))
				gasps.push_back({position, line.step});
			else if (gasping)
				gasps.back().length = position - gasps.back().start;
			was = gasping;
			++count;
			return true;
		});
		return line;
	}

	double AirForecast::firstGasp() const
	{
		double found = std::numeric_limits<double>::infinity();
		if (params.breathing == RunsOut && secondsPerQuarter > 0.0)
			play(phrase.looping() ? secondTurn() : phrase.length, [&](double elapsed, double, bool gasping)
			{
				if (gasping)
					found = elapsed;
				return !gasping;
			});
		return found;
	}
}

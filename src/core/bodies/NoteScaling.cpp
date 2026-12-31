// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/bodies/NoteScaling.h"
#include <algorithm>
#include <cmath>
#include "core/strings/Meend.h"
#include "core/strings/StringSetConstants.hpp"
#include "core/tuning/Tuning.h"
#include "core/piano/PianoConstants.hpp"
#include "core/bodies/topologies/StringTopology.h"

namespace instrument
{
	namespace
	{
		// A place on the instrument, seen from a string a finger makes `shorter`: the hand that plucks stays where it is, and
		// never comes nearer to the finger than it is to the bridge on the open string.
		double kept(double at, double shorter) { return std::clamp(at * shorter, at, std::max(at, 1.0 - at)); }
	}

	namespace
	{
		// The center setting uses the measured felt of this key. The extremes borrow the softest and hardest fits while
		// retaining the key's mass.
		HammerSpec feltOf(const PianoString *keys, const HammerSpec &measured, double hardness)
		{
			const double bias = (hardness - DEFAULT_HARDNESS) / DEFAULT_HARDNESS;
			const auto &other = keys[bias < 0.0 ? 0 : piano::KEY_COUNT - 1].response.hammer;
			auto felt = measured;
			auto morph = [t = std::abs(bias)](double x, double y) { return x + t * (y - x); };
			felt.stiffness = std::exp(morph(std::log(felt.stiffness), std::log(other.stiffness)));
			felt.memory = morph(felt.memory, other.memory);
			felt.exponent = morph(felt.exponent, other.exponent);
			felt.relaxation = morph(felt.relaxation, other.relaxation);
			return felt;
		}

		// The hammer a piano has for this note, on a string that is not its own: the same felt covers another share of it.
		void strikeWithFelt(BodyModuleParams &q, const NoteMap &map, double hardness, double frequency)
		{
			if (map.hammers == nullptr)
				return;
			const auto key = std::clamp(std::lround(Tuning::noteOf(frequency)) - piano::FIRST_NOTE, 0L, piano::KEY_COUNT - 1L);
			const auto &own = map.hammers[key];
			q.piano.hammer = feltOf(map.hammers, own.response.hammer, hardness);
			q.piano.hammer.widthFraction *= own.length / q.size;
		}
	}

	BodyModuleParams NoteScaling::apply(const BodyModuleParams &params, const NoteMap &map, double frequency, double drift)
	{
		if (!map.active || !(frequency > 0.0))
			return params;

		// Beyond the map's ends the body keeps the last solved shape; the note itself stays exact.
		const auto place = [](double hz) { return std::clamp(Tuning::noteOf(hz) - NOTE_MAP_LOWEST_NOTE, 0.0, NOTE_MAP_SIZE - 1.0); };
		if (map.stringSet != GenericStrings)
		{
			// A string boundary is discrete. Never interpolate wire gauges.
			// A fractional note moves on the selected wire at fixed tension.
			const int index = wireNote(frequency);
			const auto &scale = map.notes[index];
			const double sizeRatio = params.size / DEFAULT_BODY_SIZE;
			BodyModuleParams q = params;
			q.thickness *= std::exp(scale.logThickness);
			q.piano.dispersionRatio *= scale.bending;
			q.tension *= sizeRatio * sizeRatio * std::exp(scale.logTension);
			q.wire = scale.loss.resized(params.thickness / DEFAULT_BODY_THICKNESS, sizeRatio * sizeRatio * params.tension / DEFAULT_BODY_TENSION);
			q.size *= std::exp(scale.logSize) * std::sqrt(params.tension / DEFAULT_BODY_TENSION)
					  * DEFAULT_BODY_THICKNESS / params.thickness
					  * Tuning::noteFrequency(NOTE_MAP_LOWEST_NOTE + index) / frequency;
			if (map.bodied() && scale.open > 0.0)
			{
				q.shorter = std::max(1.0, frequency / scale.open);
				if (!params.pulledOff)
					q.pos = kept(params.pos, q.shorter);
				q.pickup = kept(params.pickup, q.shorter);
			}
			strikeWithFelt(q, map, params.hardness, frequency);
			return q;
		}
		const double position = place(frequency * drift);
		const int lower = std::min(static_cast<int>(position), NOTE_MAP_SIZE - 2);
		const double t = position - lower;
		const BodyScale &a = map.notes[lower];
		const BodyScale &b = map.notes[lower + 1];

		BodyModuleParams q = params;
		q.size *= std::exp(a.logSize + t * (b.logSize - a.logSize));
		q.thickness *= std::exp(a.logThickness + t * (b.logThickness - a.logThickness));
		q.tension *= std::exp(a.logTension + t * (b.logTension - a.logTension));
		if (map.pianoKeys && params.shape > 0.0)
		{
			// All expensive solves are complete. Interpolate the response at fractional pitches,
			// retaining the closest end correction outside the measured keyboard.
			const double key = std::clamp(place(frequency) + NOTE_MAP_LOWEST_NOTE - piano::FIRST_NOTE, 0.0, piano::KEY_COUNT - 1.0);
			const int index = std::min(static_cast<int>(key), piano::KEY_COUNT - 2);
			const auto &lo = map.pianoKeys[index];
			const auto &hi = map.pianoKeys[index + 1];
			const double amount = std::clamp(params.shape, 0.0, 1.0);
			auto blend = [fraction = key - index](double x, double y) { return x + fraction * (y - x); };
			auto ratio = [&](double PianoResponse::*field)
			{
				return std::exp(amount * blend(std::log(lo.response.*field), std::log(hi.response.*field)));
			};
			q.piano.massRatio = ratio(&PianoResponse::massRatio);
			q.piano.dispersionRatio = ratio(&PianoResponse::dispersionRatio);
			q.piano.gainRatio = ratio(&PianoResponse::gainRatio);
			q.piano.stretch = ratio(&PianoResponse::stretch);
			const double loss = amount * params.loss / DEFAULT_BODY_LOSS;
			const auto &course = key - index < 0.5 ? lo.response : hi.response;
			q.piano.key = key - index < 0.5 ? index : index + 1;
			q.piano.strings = course.strings;
			q.piano.hammer = feltOf(map.pianoKeys, course.hammer, params.hardness);
			q.piano.hammer.widthFraction *= amount;
			q.piano.halfSpan = std::pow(course.halfSpan, amount);
			q.piano.sharedDecay = loss * blend(lo.response.sharedDecay, hi.response.sharedDecay);
			q.piano.decay = loss * blend(lo.response.decay, hi.response.decay);
			q.piano.quadraticDecay = loss * blend(lo.response.quadraticDecay, hi.response.quadraticDecay);
			const double offset = blend(lo.strikeFraction, hi.strikeFraction) - DEFAULT_STRIKE_POSITION;
			const double travel = params.pos < DEFAULT_STRIKE_POSITION
				? (params.pos - PARAM_POSITION_MIN) / (DEFAULT_STRIKE_POSITION - PARAM_POSITION_MIN)
				: (PARAM_POSITION_MAX - params.pos) / (PARAM_POSITION_MAX - DEFAULT_STRIKE_POSITION);
			q.pos += amount * travel * offset;
			if (map.pianoLosses != nullptr)
			{
				// What it loses by itself, as heavy and as tight as the knobs leave it beside the one of the table.
				const auto &own = map.pianoKeys[q.piano.key];
				const double density = StringTopology::linearDensity(q), plain = std::sqrt(q.tension / density) / (2.0 * frequency);
				const double weight = density * plain * q.piano.massRatio;
				q.piano.length = plain * ratio(&PianoResponse::lengthRatio);
				q.wire = map.pianoLosses[q.piano.key].resized(std::sqrt(weight / (q.piano.length * own.linearDensity)),
															  4.0 * weight * q.piano.length * frequency * frequency / own.tension);
				q.piano.peg = std::exp(blend(map.pegs[static_cast<std::size_t>(index)], map.pegs[static_cast<std::size_t>(index) + 1]));
				if (map.jawari) // a single one a key wraps on it
					q.piano.strings = 1;
			}
		}
		strikeWithFelt(q, map, params.hardness, frequency);
		return q;
	}

	void NoteScaling::bend(BodyModuleParams &params, const NoteMap *map, double &frequency)
	{
		if (params.bend == 0.0)
			return;
		const double ratio = std::exp2(params.bend / SEMITONES_PER_OCTAVE);
		frequency *= ratio;
		const bool fretless = map != nullptr && courses::neckOf(map->stringSet) == Neck::Smooth;
		if (isAirColumn(params.geom) || (params.geom == GEOM_STRING && fretless))
			params.size /= ratio;
		else if (params.geom == GEOM_STRING || params.geom == GEOM_MEMBRANE)
		{
			params.tension *= ratio * ratio;
			params.wire = params.wire.resized(1.0, ratio * ratio);
		}
	}

	double NoteScaling::pull(const NoteMap &map, double frequency, double freed)
	{
		const double position = std::clamp(Tuning::noteOf(frequency) - NOTE_MAP_LOWEST_NOTE, 0.0, NOTE_MAP_SIZE - 1.0);
		const int lower = std::min(static_cast<int>(position), NOTE_MAP_SIZE - 2);
		const auto of = [freed](const BodyScale &note) { // the curve through its three measures
			const double half = note.freer[0] - note.pull, whole = note.freer[1] - note.pull;
			return note.pull + freed * ((4.0 * half - whole) + freed * (2.0 * whole - 4.0 * half));
		};
		const double low = of(map.notes[lower]);
		return low + (position - lower) * (of(map.notes[lower + 1]) - low);
	}

	int NoteScaling::wireNote(double frequency)
	{
		const double position = std::clamp(Tuning::noteOf(frequency) - NOTE_MAP_LOWEST_NOTE, 0.0, NOTE_MAP_SIZE - 1.0);
		return static_cast<int>(std::lround(position));
	}

	BodyModuleParams NoteScaling::pulled(const BodyModuleParams &params, const NoteMap &map, double &frequency, double drift)
	{
		BodyModuleParams q = apply(params, map, frequency, drift);
		const auto &law = map.meend[wireNote(frequency)];
		if (!(params.meend > 0.0) || !(law.reach > 0.0))
			return q;
		if (law.kind == MeendKind::Press)
		{
			const double tension = Meend::tensionRatio(law, std::min(params.meend, 1.0) * law.reach);
			q.tension *= tension;
			q.wire = q.wire.resized(1.0, tension);
			frequency *= std::sqrt(tension);
			return q;
		}
		// The parda stays where the note put it: only the tension and the slanted speaking length change.
		const double pull = std::min(params.meend, 1.0) * law.reach;
		const double tension = Meend::tensionRatio(law, pull), length = Meend::lengthRatio(law, pull);
		q.tension *= tension;
		q.wire = q.wire.resized(1.0, tension);
		q.size *= length;
		frequency *= std::sqrt(tension) / length;
		return q;
	}
}

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/modules/ModuleRig.h"
#include "core/bodies/BodyConstants.hpp"
#include "core/mix/MixerConstants.hpp"
#include "core/mix/PanLaw.h"
#include "core/strings/StringSetConstants.hpp"
#include <algorithm>
#include <cmath>

namespace instrument
{
	namespace
	{
		constexpr double HEARD_SECONDS = 0.01; // over which its loudness is followed down
		constexpr double SETTLED = 1e-9;	   // of a share, so near its end that it is there

		void slide(double &now, double to)
		{
			now = std::abs(to - now) < SETTLED ? to : now + PICKUP_SMOOTHING * (to - now);
		}
	}

	void ModuleRig::prepare(double sampleRate)
	{
		gate.prepare(sampleRate, RIG_REST_SECONDS);
		keep = std::exp(-1.0 / (HEARD_SECONDS * sampleRate));
		sounding = 0.0;
	}

	void ModuleRig::configure(const BodyModuleParams &module, const NoteMap &map, double sampleRate, double turnSeconds, bool quiet)
	{
		PanLaw::gains(module.pan, panLeft, panRight);
		gate.wake();
		const bool other = !(of(map) == standing) || sampleRate != rate, turned = turnSeconds > 0.0;
		if (!quiet && sampleRate == rate && (turning || turned || (other && sounding > SILENCE_THRESHOLD)))
		{
			if (turned || !turning) // never before its strings have gone
			{
				const double seconds = turned ? turnSeconds : BODY_TURN_SECONDS;
				untilTurned = std::max(turning ? untilTurned : 0, static_cast<int>(std::ceil(seconds * rate)) + 2);
				fading = 1.0 / (seconds * rate);
			}
			turning = true;
			return;
		}
		turning = false;
		if (other)
			level = quiet ? 1.0 : 0.0;
		take(module, map, sampleRate, !quiet);
		if (other || quiet)
			loud = loudnessOf(module, map);
		if (quiet)
		{
			level = 1.0;
			bridge.land();
		}
		if (sounding <= SILENCE_THRESHOLD)
		{
			left = panLeft;
			right = panRight;
		}
	}

	void ModuleRig::take(const BodyModuleParams &module, const NoteMap &map, double sampleRate, bool rings)
	{
		const bool same = rings && sampleRate == rate;
		standing = of(map);
		rate = sampleRate;
		if (!standing.piano)
			lid.reset();
		lid.follow(map);
		bridge.configure(map.board(), sampleRate);
		freeStrings.configure(map, sampleRate, module.shape);
		if (same && (wires.replaces(map.tarab) || drones.replaces(map)))
		{
			if (untilStill == 0)
				untilStill = static_cast<int>(BODY_TURN_SECONDS * rate);
			return;
		}
		untilStill = 0;
		wires.configure(map.tarab, sampleRate);
		drones.configure(module, map, sampleRate);
	}

	void ModuleRig::stillWires(const BodyModuleParams &module, const NoteMap &map)
	{
		const double left = (untilStill - 1.0) / untilStill;
		wires.still(map.tarab, left);
		drones.still(map, left);
		if (--untilStill > 0)
			return;
		wires.configure(map.tarab, rate);
		drones.configure(module, map, rate);
	}

	double ModuleRig::loudnessOf(const BodyModuleParams &module, const NoteMap &map) const
	{
		return map.bodied() ? map.microphone : map.pianoKeys != nullptr ? module.shape : 1.0;
	}

	// The microphone of a hammer stands further than that of a finger. While it moves, what has been struck for the other place moves
	// that much less: only the next notes are played for the new one.
	void ModuleRig::bringMicrophone(const BodyModuleParams &module, const NoteMap &map)
	{
		softer = 1.0;
		if (turning)
			return;
		const double before = loud;
		slide(loud, loudnessOf(module, map));
		if (loud == before || !map.bodied() || before <= 0.0)
			return;
		softer = before / loud;
		bridge.soften(softer);
		freeStrings.soften(softer);
	}

	// One sample of the way from what it was to what it becomes.
	void ModuleRig::turn(const BodyModuleParams &module, const NoteMap &map)
	{
		if (!turning)
			level = std::min(1.0, level + 1.0 / (BODY_TURN_SECONDS * rate));
		else if (level = std::max(0.0, level - fading); --untilTurned <= 0)
		{
			turning = false;
			level = sounding = 0.0;
			bridge.reset();
			take(module, map, rate, false);
			bridge.land();
			loud = loudnessOf(module, map);
			settle(module, map);
		}
	}

	void ModuleRig::reset(const BodyModuleParams &module, const NoteMap &map, double sampleRate)
	{
		if (turning || untilStill > 0)
			take(module, map, sampleRate, false);
		turning = false;
		untilTurned = 0;
		level = 1.0;
		sounding = 0.0;
		drones.configure(module, map, sampleRate, true);
		lid.reset();
		bridge.reset();
		freeStrings.reset();
		wires.reset();
	}

	void ModuleRig::settle(const BodyModuleParams &module, const NoteMap &map)
	{
		boardSolo = map.pianoKeys && !map.bodied() && module.boardSolo ? 1.0 : 0.0;
		tarabSolo = map.tarab.solo ? 1.0 : 0.0;
		tarabLevel = map.tarab.level;
		hearBody(map);
	}

	void ModuleRig::strike(int action, double strength)
	{
		gate.wake();
		drones.strike(action, strength);
		wires.pluck(action, strength);
	}

	bool ModuleRig::follow(const BodyModuleParams &module, const NoteMap &map)
	{
		attached = false;
		if (turning || level < 1.0)
			turn(module, map);
		if (untilStill > 0 && !turning)
			stillWires(module, map);
		bringMicrophone(module, map);
		const bool moves = map.board() != nullptr;
		if (!moves && !standing.board && bodyShare == 0.0 && tarabSolo == 0.0 && tarabLevel == 0.0 && boardSolo == 0.0)
			return false;
		if (turning) // what goes is heard as it was, to the end
			return standing.board;
		slide(bodyShare, moves ? map.listen : 0.0);
		slide(tarabSolo, moves && map.tarab.solo ? 1.0 : 0.0);
		slide(tarabLevel, moves ? map.tarab.level : 0.0);
		slide(boardSolo, moves && map.pianoKeys != nullptr && !map.bodied() && module.boardSolo ? 1.0 : 0.0);
		return standing.board;
	}

	void ModuleRig::attach(ResonatorBank &strings, double grip)
	{
		attached = true;
		strings.hold(grip);
		if (softer != 1.0)
			strings.soften(softer);
		if (standing.piano)
			freeStrings.occupy(strings);
		bridge.connect(strings);
	}

	void ModuleRig::exchange(bool lifted)
	{
		if (attached)
			gate.wake();
		else if (gate.resting())
			return;
		drones.connect(bridge);
		bridge.tick(standing.piano ? &freeStrings : nullptr, lifted, wires.enabled() ? &wires : nullptr);
	}

	double ModuleRig::radiate(const BodyModuleParams &module, const NoteMap &map, double sampleRate, double gateGain)
	{
		left += mixer::GATE_SMOOTHING * (panLeft - left);
		right += mixer::GATE_SMOOTHING * (panRight - right);
		const double pressure = bridge.pressure();
		const double emitted = (standing.bodied ? pressure * bodyShare : standing.piano ? lid.tick(pressure) : pressure) * loud;
		const double pickup = wires.sample() * tarabLevel;
		const double direct = drones.tick() * (1.0 - bodyShare);
		gate.observe(std::max({std::abs(emitted / board::REFERENCE_PRESSURE), std::abs(direct), std::abs(wires.sample())}), SILENCE_THRESHOLD);
		const double sent = ((1.0 - tarabSolo) * (emitted / board::REFERENCE_PRESSURE + direct) + pickup) * level;
		sounding = std::max(std::abs(sent), sounding * keep);
		const double signal = sent * module.outMix * gateGain;
		if (std::abs(signal) < MODULE_DIVERGENCE_LIMIT)
			return signal;
		reset(module, map, sampleRate);
		return 0.0;
	}

	void ModuleRig::shine(ModuleLight &light, const NoteMap &map) const
	{
		auto path = map.path(1.0);
		if (!gate.resting())
			drones.shine(light, path);
		path.taken = tarabLevel; // the wires under the strings have their own pickup
		wires.shine(light, path);
	}
}

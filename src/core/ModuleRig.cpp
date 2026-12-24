// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/ModuleRig.h"
#include "core/BodyConstants.hpp"
#include "core/PanLaw.h"
#include "core/StringSetConstants.hpp"
#include <algorithm>
#include <cmath>

namespace instrument
{
	void ModuleRig::prepare(double sampleRate) { gate.prepare(sampleRate, RIG_REST_SECONDS); }

	void ModuleRig::configure(const BodyModuleParams &module, const NoteMap &map, double sampleRate)
	{
		PanLaw::gains(module.pan, left, right);
		gate.wake();
		if (!map.pianoKeys)
			lid.reset();
		bridge.configure(map.board(), sampleRate);
		freeStrings.configure(map, sampleRate, module.shape);
		wires.configure(map.tarab, sampleRate);
		drones.configure(module, map, sampleRate);
	}

	void ModuleRig::reset(const BodyModuleParams &module, const NoteMap &map, double sampleRate)
	{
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
		if (!map.board())
		{
			boardSolo = tarabSolo = tarabLevel = bodyShare = 0.0;
			return false;
		}
		bodyShare += PICKUP_SMOOTHING * (map.listen - bodyShare);
		tarabSolo += PICKUP_SMOOTHING * (static_cast<double>(map.tarab.solo) - tarabSolo);
		tarabLevel += PICKUP_SMOOTHING * (map.tarab.level - tarabLevel);
		boardSolo += PICKUP_SMOOTHING * (static_cast<double>(map.pianoKeys != nullptr && !map.bodied() && module.boardSolo) - boardSolo);
		return true;
	}

	void ModuleRig::attach(ResonatorBank &strings, bool piano)
	{
		attached = true;
		if (piano)
			freeStrings.occupy(strings);
		bridge.connect(strings);
	}

	void ModuleRig::exchange(bool piano, bool lifted)
	{
		if (attached)
			gate.wake();
		else if (gate.resting())
			return;
		drones.connect(bridge);
		bridge.tick(piano ? &freeStrings : nullptr, lifted, wires.enabled() ? &wires : nullptr);
	}

	double ModuleRig::radiate(const BodyModuleParams &module, const NoteMap &map, double sampleRate, double gateGain)
	{
		const double pressure = bridge.pressure();
		const double emitted = map.bodied() ? pressure * bodyShare * map.microphone : map.pianoKeys ? lid.tick(pressure, map) * module.shape : pressure;
		const double pickup = wires.sample() * tarabLevel;
		const double direct = drones.tick() * (1.0 - bodyShare);
		gate.observe(std::max({std::abs(emitted / board::REFERENCE_PRESSURE), std::abs(direct), std::abs(wires.sample())}), SILENCE_THRESHOLD);
		const double signal = ((1.0 - tarabSolo) * (emitted / board::REFERENCE_PRESSURE + direct) + pickup) * module.outMix * gateGain;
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

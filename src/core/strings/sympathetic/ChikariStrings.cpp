// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/strings/sympathetic/ChikariStrings.h"
#include "core/bodies/MaterialLibrary.h"
#include "core/strings/StringSetConstants.hpp"
#include <algorithm>
#include <cmath>

namespace instrument
{
	void ChikariStrings::configure(const BodyModuleParams &module, const NoteMap &map, double sr, bool reset)
	{
		const auto &next = map.chikari;
		if (!next.enabled && !plan.enabled)
			return;
		const auto &steel = MaterialLibrary::get(MATERIAL_STEEL);
		for (int i = 0; i < chikari::COUNT; ++i)
		{
			const auto &wire = next.wires[i];
			const bool keep = !reset && sr == rate && keeps(i, next);
			if (!keep)
			{
				picks[i].stop();
				delay[i] = -1;
				bodies[i].reset();
			}
			if (!next.enabled || !wire)
				continue;
			auto p = module;
			p.density = steel.density;
			p.young = steel.young;
			p.thickness = chikari::GAUGE_MM[i] * courses::MM;
			p.tension = wire->tension;
			p.size = wire->length;
			p.pitchOffset = p.meend = p.detune = 0.0;
			p.pick = next.mizrab;
			p.piano = {};
			p.wire = wire->loss;
			p.shorter = map.bodied() ? courses::SITAR_LENGTH / wire->length : 1.0;
			bodies[i].setup(p, wire->hz, sr, keep, &map, true);
			auto &c = contacts[i];
			c.pick = next.mizrab;
			c.sampleRate = sr;
			c.frequency = wire->hz;
			c.force = module.force;
			c.hardness = module.hardness;
		}
		plan = next;
		rate = sr;
	}

	bool ChikariStrings::keeps(int i, const ChikariPlan &next) const
	{
		return plan.enabled && next.enabled && next.wires[i] && plan.wires[i] && next.wires[i]->hz == plan.wires[i]->hz;
	}

	bool ChikariStrings::replaces(const NoteMap &map) const
	{
		for (int i = 0; plan.enabled && i < chikari::COUNT; ++i)
			if (plan.wires[i] && !keeps(i, map.chikari) && bodies[i].transverseEnergy(1.0 / rate) > 0.0)
				return true;
		return false;
	}

	void ChikariStrings::still(const NoteMap &map, double left)
	{
		for (int i = 0; plan.enabled && i < chikari::COUNT; ++i)
			if (plan.wires[i] && !keeps(i, map.chikari))
				bodies[i].soften(left);
	}

	void ChikariStrings::strike(int key, double velocity)
	{
		if (!plan.handles(key))
			return;
		const bool sweep = key == chikari::SWEEP || key == chikari::REVERSE;
		const double speed = plan.rates.speed(velocity);
		const int count = plan.wires[chikari::PANCHAM] ? chikari::COUNT : chikari::COUNT - 1;
		for (int i = 0; i < chikari::COUNT; ++i)
		{
			if (!plan.wires[i] || (!sweep && key != chikari::KEYS[i]))
				continue;
			const int depth = chikari::HIGH_SA - i;
			const int order = key == chikari::REVERSE ? count - 1 - depth : depth;
			// A shallow stroke only catches the outside Sa. A direct key always reaches its wire.
			const double contact = sweep ? velocity - static_cast<double>(depth) / count : velocity;
			delay[i] = contact <= 0.0 ? -1 : sweep ? static_cast<int>(std::lround(rate * order / speed)) : 0;
			contacts[i].velocity = contact;
		}
	}

	void ChikariStrings::connect(SharedBridge &bridge)
	{
		if (plan.enabled)
			for (int i = 0; i < chikari::COUNT; ++i)
				if (plan.wires[i])
					bridge.connect(bodies[i]);
	}

	void ChikariStrings::shine(ModuleLight &light, const SoundPath &path) const
	{
		if (plan.enabled)
			for (int i = 0; i < chikari::COUNT; ++i)
				if (plan.wires[i])
					light.strings.drones[static_cast<std::size_t>(i)].add(bodies[i].shine(light, 1.0 / rate, path, false), 1.0);
	}

	double ChikariStrings::tick()
	{
		double out = 0.0;
		if (plan.enabled)
			for (int i = 0; i < chikari::COUNT; ++i)
			{
				if (!plan.wires[i])
					continue;
				if (delay[i] >= 0 && delay[i]-- == 0)
					picks[i].noteOn(contacts[i]);
				out += bodies[i].tick(picks[i].next({}), 0.0, 1.0 / rate);
			}
		return out;
	}
}

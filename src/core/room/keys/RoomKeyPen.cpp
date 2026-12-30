// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/room/keys/RoomKeyPen.h"
#include <algorithm>
#include <cmath>
#include "core/modules/ParameterRegistry.h"
#include "core/room/keys/RoomKeyDesign.h"

namespace instrument
{
	RoomKeyPen::RoomKeyPen(State &s, int m) : state(s), module(m), prefix(ParameterRegistry::modulePrefix(m)) {}

	RoomKeyPen::~RoomKeyPen()
	{
		for (auto *parameter : held)
			parameter->endChangeGesture();
	}

	RoomKeyShape RoomKeyPen::read(const State &state, int module)
	{
		return RoomKeyDesign::shape(module, [&state](const std::string &id) { return state.getRawParameterValue(id)->load(); });
	}

	void RoomKeyPen::write(const juce::String &suffix, double value)
	{
		auto *parameter = state.getParameter(prefix + suffix);
		if (std::find(held.begin(), held.end(), parameter) == held.end())
		{
			parameter->beginChangeGesture();
			held.push_back(parameter);
		}
		parameter->setValueNotifyingHost(parameter->convertTo0to1(static_cast<float>(value)));
	}

	void RoomKeyPen::choose(int curve)
	{
		auto shape = read(state, module);
		if (curve == RoomKeyDrawn && shape.curve != RoomKeyDrawn)
		{
			if (!RoomKeyShape::turns(shape.curve)) // it is the same for all the keyboard, whatever the phase and the repeats
			{
				write(roomkeys::REPEATS_ID, 0.0);
				write(roomkeys::PHASE_ID, -state.getRawParameterValue(ROOM_KEY_PHASE_ID)->load());
				shape.period = roomkeys::period(0);
			}
			shape.phaseDegrees = 0.0; // it goes on moving the copy
			for (int k = 0; k < RoomKeyShape::POINTS; ++k)
				write(roomkeys::pointId(k), 1.0 - RoomKeyDesign::proximity(module, RoomKeyDesign::keyOf(k, shape), shape));
		}
		write(roomkeys::CURVE_ID, curve);
	}

	void RoomKeyPen::draw(double fromKey, double fromHeight, double toKey, double toHeight)
	{
		if (read(state, module).curve != RoomKeyDrawn)
			choose(RoomKeyDrawn);
		const auto shape = read(state, module);
		const double low = std::min(fromKey, toKey), high = std::max(fromKey, toKey), length = toKey - fromKey;
		for (int k = 0; k < RoomKeyShape::POINTS; ++k)
		{
			const double first = RoomKeyDesign::keyOf(k, shape);
			// Where this point comes back last along the stroke, and nearest to its end.
			const double under = std::remainder(first - toKey, shape.period) + toKey;
			const double passed = length >= 0.0 ? first + std::floor((high - first) / shape.period) * shape.period : first + std::ceil((low - first) / shape.period) * shape.period;
			if (passed >= low && passed <= high && length != 0.0)
				write(roomkeys::pointId(k), fromHeight + (passed - fromKey) / length * (toHeight - fromHeight));
			else if (std::abs(under - toKey) <= 0.5 * shape.period / RoomKeyShape::POINTS)
				write(roomkeys::pointId(k), toHeight);
		}
	}

	void RoomKeyPen::reset()
	{
		write(roomkeys::REPEATS_ID, 0.0);
		write(roomkeys::PHASE_ID, 0.0);
		choose(RoomKeyZone);
	}
}

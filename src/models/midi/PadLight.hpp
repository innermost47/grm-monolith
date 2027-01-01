// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <string>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	enum class PadLight { Off, On, Waiting }; // waiting: it blinks until the bar it was asked for

	// What one link asks of the pad it comes from.
	struct PadWish
	{
		int link = -1; // as MidiButtons packs them
		PadLight light = PadLight::Off;
		int module = -1; // whose colour it is
	};

	// How a controller lights a pad: a message in hexadecimal, where a letter stands for what changes (PadMessage). The artist writes it.
	struct PadLamp
	{
		static constexpr int OTHERS = NUM_MODULES, FIRST = 36; // the buttons of no module; C1, where a row of pads usually begins
		std::string lights = "S N V"; // its own note, or its own controller, sent back: what most of them understand. Empty: no light
		std::string darkens;		  // what puts it out, empty for the same message with a value of 0
		int first = FIRST;			  // the number of the first pad, for those that are called by their place
		std::array<int, NUM_MODULES + 1> values{127, 127, 127, 127, 127}; // when it is lit: a brightness or a colour

		bool operator==(const PadLamp &o) const { return lights == o.lights && darkens == o.darkens && first == o.first && values == o.values; }
		bool operator!=(const PadLamp &o) const { return !(*this == o); }
	};

	struct PadLampProfile
	{
		std::string name, shortName, family;
		PadLamp lamp;
		std::string device; // part of the name of the controllers it is given to by itself

		bool sameAs(const PadLampProfile &o) const { return lamp == o.lamp; }
	};
}

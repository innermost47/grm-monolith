// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <string>

namespace instrument
{
	// The choice that names the instrument a module is, for its body and what excites it: a drum, a string set, a flute...
	class ModuleInstrument
	{
	public:
		using Reader = std::function<float(const std::string &)>; // of a parameter, by its suffix
		// The suffix of that parameter, empty when the body is played as it is.
		static std::string suffix(int geom, int exciter, bool keytrack);
		// What it is called: "Sitar", "Tabla (dayan)", or the body when it has no name.
		static std::string name(const Reader &value);
		// The same from one version to the next, whatever it is called: that parameter and its choice.
		static std::string id(const Reader &value);
		// The line a menu of the instrument stands on for the choice it keeps, when an older sound says it in another way: a piano
		// whose strings had no name, on its own table whatever body it kept; the matter of the strings said by the module.
		static int line(const Reader &value, const std::string &suffix, int choice);
	};
}

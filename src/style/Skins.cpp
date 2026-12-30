// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "style/Skins.h"
#include "core/mix/InputConstants.hpp"
#include "models/window/ui.hpp"

namespace
{
	instrument::LookValues &worn()
	{
		static instrument::LookValues look;
		return look;
	}

	// The grounds, the lines and the words; the accents are written one by one.
	ui::Palette grounds(std::uint32_t deepest, std::uint32_t dark, std::uint32_t panel, std::uint32_t raised, std::uint32_t line, std::uint32_t words, std::uint32_t quiet, std::uint32_t accent, std::uint32_t accentLight)
	{
		ui::Palette p;
		p.obsidian = deepest;
		p.charcoalDark = dark;
		p.charcoal = panel;
		p.charcoalLight = raised;
		p.deepSlate = raised;
		p.darkGrey = line;
		p.warmWhite = words;
		p.mediumGrey = p.steelGrey = quiet;
		p.coolGrey = p.mutedSteel = juce::Colour(quiet).darker(0.25f).getARGB();
		p.gold = p.amberWarm = accent;
		p.goldLight = accentLight;
		return p;
	}
}

const std::vector<ui::Skin> &Skins::all()
{
	static const std::vector<ui::Skin> skins = {
		{"Lacquer and cloth", ui::Palette{}, {0xffC96F4F, 0xff79A9AA, 0xff8DB283, 0xff9C86B8, 0xffC98AA0, 0xffB7A85E, 0xff7E93C4, 0xffB58A6A}},
		{"Night city", grounds(0xff0B0D18, 0xff10131F, 0xff171B2B, 0xff262C42, 0xff47506E, 0xffE6EAF6, 0xffA3ACC6, 0xff6FD3E3, 0xffB6F0F6),
		 {0xffFF6FA3, 0xff55C7E8, 0xffB58CFF, 0xffF2C14E, 0xff6EE7B0, 0xffFF9466, 0xff7F9BFF, 0xffE57BE0}, 0xffB9CCFF, 0.35f},
		{"Moss and stone", grounds(0xff0F1410, 0xff141A15, 0xff1C241D, 0xff2C372D, 0xff505E50, 0xffE7ECE2, 0xffA7B3A2, 0xffBFCB7E, 0xffE2EBB0),
		 {0xff9DBF73, 0xff7FB8A4, 0xffC9B27A, 0xff94A6B8, 0xffB99AA8, 0xffD0906A, 0xff7FA3C2, 0xffAFAF9A}, 0xffE4FFD8, 0.9f},
		{"Embers", grounds(0xff150A09, 0xff1C0E0C, 0xff281412, 0xff3B201C, 0xff68403A, 0xffF5E6DE, 0xffC2A39A, 0xffF08A3E, 0xffFFC68A),
		 {0xffE8553D, 0xffEFA33C, 0xffC94F7C, 0xffD9B08C, 0xffB86BD0, 0xffF27F6B, 0xffA8B06A, 0xff8FA8C0}, 0xffFFB08A, 1.1f},
		{"Glacier", grounds(0xff0D1418, 0xff121B20, 0xff1A262D, 0xff2A3A43, 0xff4C626E, 0xffEDF5F8, 0xffA6B9C2, 0xffA9D8E6, 0xffDDF4FA),
		 {0xff86C5DA, 0xffB4BEE0, 0xff8FD0BC, 0xffD8B6C8, 0xffE3CDA0, 0xff7FA8E0, 0xffC2DDE0, 0xffB69BD6}, 0xffDDF6FF, 0.6f},
	};
	jassert(skins.size() == instrument::SkinCount);
	return skins;
}

int Skins::id() { return worn().skin; }
const ui::Skin &Skins::current() { return all()[static_cast<std::size_t>(worn().skin)]; }
void Skins::wear(const instrument::LookValues &look) { worn() = look; }

const ui::Skin &Skins::ofModule(int module)
{
	return module < instrument::NUM_MODULES ? all()[static_cast<std::size_t>(worn().skinOf(module))] : current();
}

const ui::Palette &ui::palette() { return Skins::current().palette; }
const ui::Palette &ui::modulePalette(int module) { return Skins::ofModule(module).palette; }

juce::Colour ui::moduleColour(int module)
{
	const auto &colours = Skins::ofModule(module).modules;
	// The two unseated tracks have no strip. Reserve the second half of every skin for inputs.
	const int index = instrument::input::external(module) ? instrument::NUM_MODULES + module - instrument::place::FIRST_INPUT : module;
	return juce::Colour(colours[static_cast<std::size_t>(index) % colours.size()]);
}

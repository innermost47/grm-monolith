// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/bodies/StringsMotion.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include "core/modules/ParameterRegistry.h"
#include "core/strings/StringLayout.h"
#include "core/strings/StringSetConstants.hpp"
#include "core/strings/sympathetic/TarabTuning.h"
#include "widgets/bodies/Swing.h"

using namespace instrument;

namespace
{
	enum Menu { Set, Material, Matter, Drones, Pancham, Tarab, Raga, Tonic, FirstWire };
	constexpr float SLOWED = 1.0f / 3.0f; // of the octaves between two strings, what is left between their paces

	// `peak`: of the whole module, each string giving its share of the power.
	template <class Lights>
	void follow(std::vector<ui::StringPose> &strings, const Lights &each, float peak, double elapsed)
	{
		for (std::size_t i = 0; i < strings.size(); ++i)
		{
			auto &string = strings[i];
			string.energy = Swing::follow(string.energy, peak * std::sqrt(each[i].power), elapsed);
			if (each[i].power > 0.0f)
				string.speaking = each[i].speaking;
		}
	}
}

StringsMotion::StringsMotion(UiContext &context, int m) : ui(context), module(m)
{
	const std::string prefix = ParameterRegistry::modulePrefix(module);
	std::vector<std::string> ids{"string_set", "material", courses::MATTER_ID, chikari::ENABLE_ID, chikari::PA_ID, tarab::ENABLE_ID, tarab::RAGA_ID, tarab::TONIC_ID};
	for (int i = 0; i < tarab::CAPACITY; ++i)
		ids.push_back(TarabTuning::wireId(i));
	for (const auto &id : ids)
		menus.push_back(ui.state.getRawParameterValue(juce::String(prefix + id)));
}

bool StringsMotion::refresh()
{
	bool other = read.size() != menus.size();
	read.resize(menus.size());
	for (std::size_t i = 0; i < menus.size(); ++i)
		other |= std::exchange(read[i], menus[i]->load()) != read[i];
	if (other)
		lay();
	return other;
}

void StringsMotion::lay()
{
	const auto choice = [this](std::size_t menu) { return juce::roundToInt(read[menu]); };
	const auto set = static_cast<StringSet>(choice(Set));
	const auto posed = [](const std::vector<LaidString> &laid)
	{
		std::vector<ui::StringPose> strings;
		for (const auto &string : laid)
			strings.emplace_back().laid = string;
		return strings;
	};
	now = {};
	now.played = posed(StringLayout::played(set, courses::matterOf(set, choice(Matter), choice(Material))));
	now.ownMetal = !now.played.empty();
	if (now.played.empty()) // every key has its string: one stands for them all
		now.played.push_back({{1.0, 1.0, 1.0}});
	if (courses::hasChikari(set) && choice(Drones) != 0)
		now.drones = posed(StringLayout::drones(set, choice(Raga), choice(Pancham) != 0));
	if (choice(Tarab) != 0)
	{
		std::vector<int> wires;
		for (std::size_t i = FirstWire; i < menus.size(); ++i)
			wires.push_back(choice(i));
		now.sympathetic = posed(StringLayout::sympathetic(set, choice(Raga), choice(Tonic), wires));
	}
	double longest = 0.0, thick = 0.0;
	for (const auto &string : now.played)
	{
		longest = std::max(longest, string.laid.length);
		thick += string.laid.diameter / static_cast<double>(now.played.size());
	}
	const double lowest = now.played.front().laid.hz;
	for (auto *strings : {&now.played, &now.drones, &now.sympathetic})
		for (auto &string : *strings)
			if (string.there())
			{
				string.reach = static_cast<float>(std::min(1.0, string.laid.length / longest));
				string.gauge = static_cast<float>(string.laid.diameter / thick);
				string.pace = std::exp2(SLOWED * static_cast<float>(std::log2(string.laid.hz / lowest)));
			}
}

void StringsMotion::advance(float peak, double elapsed)
{
	const auto &heard = ui.light[module].strings;
	if (now.played.size() == 1)
		now.played.front().energy = Swing::follow(now.played.front().energy, peak, elapsed);
	else
		follow(now.played, heard.played, peak, elapsed);
	follow(now.drones, heard.drones, peak, elapsed);
	follow(now.sympathetic, heard.sympathetic, peak, elapsed);
}

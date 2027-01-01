// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/mapping/MappingNames.h"
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"
#include "widgets/knobs/KnobTexts.h"

using instrument::MappingTarget;
using instrument::ParameterRegistry;
using instrument::ParamType;

namespace
{
	const instrument::ParamDef &defOf(int parameter) { return ParameterRegistry::definitions()[static_cast<std::size_t>(parameter)]; }

	int ownerOf(const std::string &id)
	{
		for (int m = 0; m < instrument::NUM_MODULES; ++m)
			if (id.rfind(ParameterRegistry::modulePrefix(m), 0) == 0)
				return m;
		return -1;
	}
}

MappingTarget MappingNames::knob(const juce::String &parameterId)
{
	const auto &all = ParameterRegistry::definitions();
	const auto found = std::find_if(all.begin(), all.end(), [&](const auto &def) { return parameterId == juce::String(def.id); });
	return found == all.end() ? MappingTarget{} : MappingTarget::knob(static_cast<int>(found - all.begin()));
}

int MappingNames::moduleOf(const MappingTarget &target)
{
	using namespace instrument::midibutton;
	if (target.isKnob())
		return ownerOf(defOf(target.index).id);
	return target.index >= Launch && target.index < Bank ? (target.index - Launch) % instrument::place::SEATED : -1;
}

juce::String MappingNames::of(const UiContext &ui, const MappingTarget &target)
{
	if (!target.isSet())
		return {};
	if (!target.isKnob())
		return instrument::MidiButtons::nameOf(target.index);
	const auto &def = defOf(target.index);
	const int module = ownerOf(def.id);
	if (module < 0)
		return def.name;
	const auto view = ui.modules.of(module).view(def.id.substr(ParameterRegistry::modulePrefix(module).size()));
	return juce::String(instrument::MODULE_NAMES[module]) + ", " + juce::String(view.label.empty() ? def.name : view.label);
}

juce::String MappingNames::value(const UiContext &, int parameter, float share)
{
	const auto &def = defOf(parameter);
	if (def.type == ParamType::Bool)
		return share >= 0.5f ? "On" : "Off";
	const float value = def.valueAt(share);
	if (!def.choices.empty())
		return def.choices[static_cast<std::size_t>(juce::jlimit(0, static_cast<int>(def.choices.size()) - 1, juce::roundToInt(value)))];
	if (const auto told = knobTexts::of(juce::String(def.id).fromFirstOccurrenceOf("_", false, false)))
		return told(value);
	const float size = std::abs(value);
	return juce::String(value, size >= 100.0f ? 0 : size >= 10.0f ? 1 : 2) + (def.unit.empty() ? juce::String() : " " + juce::String(def.unit));
}

std::optional<float> MappingNames::read(const UiContext &, int parameter, const juce::String &typed)
{
	const auto &def = defOf(parameter);
	const auto text = typed.trim();
	if (def.type == ParamType::Bool)
		return text.equalsIgnoreCase("on") || text.getIntValue() > 0 ? 1.0f : 0.0f;
	for (std::size_t i = 0; i < def.choices.size(); ++i)
		if (text.equalsIgnoreCase(juce::String(def.choices[i])))
			return def.travelOf(static_cast<float>(i));
	if (!text.containsAnyOf("0123456789"))
		return std::nullopt;
	return def.travelOf(text.replaceCharacter(',', '.').getFloatValue());
}

float MappingNames::stepOf(int parameter)
{
	const auto &def = defOf(parameter);
	return def.type == ParamType::Bool ? 1.0f : def.choices.size() > 1 ? 1.0f / static_cast<float>(def.choices.size() - 1) : 0.01f;
}

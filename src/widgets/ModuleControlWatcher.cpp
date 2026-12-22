// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "models/StringSet.hpp"
#include "ModuleControlWatcher.h"
#include "../core/ModuleControls.h"
#include "../core/ModulePower.hpp"
#include "../core/CoreConstants.hpp"
#include "../core/DrumConstants.hpp"
#include "../core/FluteConstants.hpp"
#include "../core/JingleConstants.hpp"
#include "../models/ModuleGeom.hpp"
#include "../models/ExciterType.hpp"
#include "../core/VocalConstants.hpp"
#include "../core/MouthConstants.hpp"
#include "../core/ParameterRegistry.h"
#include <algorithm>

namespace
{
	constexpr const char *WATCHED[] = {"geom", instrument::power::ID, "exciter", "keytrack", "keyboard", instrument::SEQ_ROUTE_ID, instrument::AUTO_TANPURA_ID, instrument::vocal::STYLE_ID, "string_set", "string_bridge", "shape", instrument::drums::PARAMETER, instrument::jingles::PARAMETER, instrument::flutes::PARAMETER};
}

ModuleControlWatcher::ModuleControlWatcher(juce::AudioProcessorValueTreeState &state, const juce::String &modulePrefix, std::function<void()> changed)
	: apvts(state), prefix(modulePrefix), onChange(std::move(changed))
{
	module = apvts.getParameter(prefix + "geom") != nullptr;
	if (!module)
		return;
	for (const auto *suffix : WATCHED)
		apvts.addParameterListener(prefix + suffix, this);
}

ModuleControlWatcher::~ModuleControlWatcher()
{
	cancelPendingUpdate();
	if (!module)
		return;
	for (const auto *suffix : WATCHED)
		apvts.removeParameterListener(prefix + suffix, this);
}

int ModuleControlWatcher::read(const char *suffix) const
{
	const auto *value = apvts.getRawParameterValue(prefix + suffix);
	return value != nullptr ? static_cast<int>(std::lround(value->load())) : 0;
}

int ModuleControlWatcher::body() const
{
	return instrument::power::soundingBody(static_cast<float>(read(instrument::power::ID)), read("geom"));
}

int ModuleControlWatcher::drum() const { return read(instrument::drums::PARAMETER); }

bool ModuleControlWatcher::hasStringOptions() const
{
	return module && body() == instrument::GEOM_STRING && read("keytrack") != 0;
}

bool ModuleControlWatcher::hasPlayOptions() const
{
	return module && !bodyOff() && body() != instrument::GEOM_STRING;
}

bool ModuleControlWatcher::usesLips() const
{
	return module && read("exciter") == instrument::ExciterLips;
}

bool ModuleControlWatcher::hasMouth() const
{
	return module && (body() == instrument::GEOM_VOCAL_TRACT || usesLips());
}

bool ModuleControlWatcher::hasSnares() const
{
	return module && instrument::drivesSnareUnit(body());
}

bool ModuleControlWatcher::bodyOff() const
{
	return body() == instrument::GEOM_OFF;
}

bool ModuleControlWatcher::hasDirectInput() const
{
	return read("keyboard") != 0 || read(instrument::SEQ_ROUTE_ID) != 0 ||
		(hasStringOptions() && read("string_set") == instrument::Tanpura && read(instrument::AUTO_TANPURA_ID) != 0);
}

instrument::ControlView ModuleControlWatcher::view(const std::string &suffix) const
{
	return instrument::ModuleControls::view(suffix, {body(), read("exciter"), read("keytrack") != 0, read(instrument::vocal::STYLE_ID),
		read("string_set"), read("string_bridge"), exciter() == instrument::ExciterStrike && apvts.getRawParameterValue(prefix + "shape")->load() > 0.0f, read(instrument::drums::PARAMETER), read(instrument::jingles::PARAMETER), read(instrument::flutes::PARAMETER)});
}

void ModuleControlWatcher::handleAsyncUpdate()
{
	if (onChange)
		onChange();
}

bool ModuleControlWatcher::owns(const std::string &suffix) const
{
	const auto &snares = instrument::ParameterRegistry::snareUnitSuffixes();
	if (std::find(snares.begin(), snares.end(), suffix) != snares.end())
		return hasSnares();
	for (const auto &organ : instrument::mouth::ORGANS)
		if (suffix == organ.id)
			return hasMouth();
	return suffix.rfind("lip_", 0) != 0 || usesLips();
}

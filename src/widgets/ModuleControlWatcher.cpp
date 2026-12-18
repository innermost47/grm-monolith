// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "ModuleControlWatcher.h"
#include "../core/ModuleControls.h"
#include "../models/ModuleGeom.hpp"
#include "../models/ExciterType.hpp"

namespace
{
	constexpr const char *WATCHED[] = {"geom", "exciter", "keytrack", "keyboard"};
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

bool ModuleControlWatcher::hasPianoOptions() const
{
	return module && read("geom") == instrument::GEOM_STRING && read("exciter") == instrument::ExciterStrike && read("keytrack") != 0;
}

bool ModuleControlWatcher::usesLips() const
{
	return module && read("exciter") == instrument::ExciterLips;
}

bool ModuleControlWatcher::hasSnares() const
{
	return module && instrument::drivesSnareUnit(read("geom"));
}

bool ModuleControlWatcher::bodyOff() const
{
	return read("geom") == instrument::GEOM_OFF;
}

bool ModuleControlWatcher::keyboardEnabled() const
{
	return read("keyboard") != 0;
}

instrument::ControlView ModuleControlWatcher::view(const std::string &suffix) const
{
	return instrument::ModuleControls::view(suffix, read("geom"), read("exciter"), read("keytrack") != 0);
}

void ModuleControlWatcher::handleAsyncUpdate()
{
	if (onChange)
		onChange();
}

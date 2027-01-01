// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "core/modules/InstrumentNames.h"
#include "widgets/keys/tuning/TuningShifts.h"
#include "widgets/modules/ModuleControlWatcher.h"

// What every module is now, for the parts of the window that speak of it from outside: what its knobs mean, what its
// instrument is called.
class ModuleViews
{
public:
	ModuleViews(juce::AudioProcessorValueTreeState &state, const instrument::InstrumentNames &names);
	const ModuleControlWatcher &of(int module) const { return *watchers[static_cast<std::size_t>(module)]; }
	juce::String nameOf(int module) const;							// the name its instrument was given, else its own
	juce::String saidOf(int module) const;							// the same, "Tanpura, off" when it is switched off
	const TuningShifts::Cents &shiftsOf(int module) const { return shifts.of(module); } // of its scale
	int version() const { return changes + given.version(); } // grows with each change

private:
	const instrument::InstrumentNames &given;
	std::vector<std::unique_ptr<ModuleControlWatcher>> watchers;
	std::vector<juce::String> names; // of the instruments by themselves
	int changes = 0;
	const TuningShifts shifts;
};

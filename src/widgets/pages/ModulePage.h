// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>

// One page of a module in Focus: its settings about one subject.
class ModulePage : public juce::Component
{
public:
	virtual void refresh() = 0; // the module changed: what each setting means now, and which are heard
};

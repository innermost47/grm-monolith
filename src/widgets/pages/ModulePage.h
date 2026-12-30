// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/pages/PageParts.h"

// One page of a module in Focus: its settings about one subject.
class ModulePage : public juce::Component
{
public:
	explicit ModulePage(juce::Colour colour) : parts(*this, colour) { parts.onTurn = [this] { resized(); }; }
	void remember(std::atomic<int> &position) { parts.remember(position); }
	virtual void refresh() = 0; // the module changed: what each setting means now, and which are heard

protected:
	PageParts parts;
};

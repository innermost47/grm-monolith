// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include "MenuPill.h"
#include "Popover.h"
#include "QuantizePanel.h"

// Says the grid of the phrase, and opens it.
class QuantizePill final : public MenuPill
{
public:
	explicit QuantizePill(PhraseSheet &sheet);
	void refresh(); // the phrase changed

private:
	PhraseSheet &sheet;
	std::unique_ptr<Popover> popover;
	juce::Component::SafePointer<QuantizePanel> panel;
};

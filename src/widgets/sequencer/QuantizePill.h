// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include "widgets/shell/MenuPill.h"
#include "widgets/shell/Popover.h"
#include "widgets/sequencer/QuantizePanel.h"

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

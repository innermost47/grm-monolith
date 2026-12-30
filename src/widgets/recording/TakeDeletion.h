// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/shell/UiContext.h"

// The one way a take is deleted, from the list as from the editor: with a yes, to the trash.
class TakeDeletion
{
public:
	// `then`: what went wrong, empty when it is gone.
	static void ask(UiContext &ui, juce::Component &owner, const juce::File &take, std::function<void(const juce::String &problem)> then);
};

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "IconButton.h"
#include "UiContext.h"

// The sounds of one module: a menu of those of the factory and of the user, to take, to save and to delete.
class ModuleSoundButton final : public IconButton
{
public:
	ModuleSoundButton(UiContext &context, int module);
	juce::PopupMenu menu(); // each line does what it says

private:
	void take(const juce::String &userName, int factoryIndex);
	void save();
	void remove(const juce::String &name);
	void tell(const juce::String &message);

	UiContext &ui;
	const int module;
};

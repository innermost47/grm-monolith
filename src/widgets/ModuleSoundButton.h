// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <optional>
#include "../models/ModuleSound.hpp"
#include "IconButton.h"
#include "LibraryMenu.h"

// The sounds of one module: a menu of those of the factory and of the user, to take, to save and to delete.
class ModuleSoundButton final : public IconButton
{
public:
	ModuleSoundButton(UiContext &context, int module);
	juce::PopupMenu menu(); // each line does what it says

private:
	bool take(const std::optional<instrument::ModuleSound> &sound, const juce::String &called); // its instrument is called so

	UiContext &ui;
	const int module;
	LibraryMenu mine;
};

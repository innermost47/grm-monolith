// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "IconButton.h"
#include "ModuleShelf.h"
#include "SoundBrowser.h"

// Opens the browser of the sounds one module can take.
class ModuleSoundButton final : public IconButton
{
public:
	ModuleSoundButton(UiContext &context, int module);

private:
	std::unique_ptr<Popover> browser;
};

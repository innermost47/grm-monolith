// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/room/RoomKeyLayout.hpp"
#include "widgets/projects/LibraryPill.h"

// How the keys move the four modules, by its name: those that come with the plugin and the user's, which every project finds.
class RoomKeyLayoutMenu final : public LibraryPill<instrument::RoomKeyLayout>
{
public:
	explicit RoomKeyLayoutMenu(UiContext &context);

private:
	void dress(juce::PopupMenu::Item &line, const instrument::RoomKeyLayout &layout) const override;
};

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "ModuleCard.h"
#include "RoomCard.h"
#include "SympathyGraph.h"

// Every module side by side, what ties them, and the room they are in.
class OverviewPage final : public juce::Component
{
public:
	explicit OverviewPage(UiContext &context);
	void resized() override;

private:
	std::vector<std::unique_ptr<ModuleCard>> cards;
	SympathyGraph sympathy;
	RoomCard room;
};

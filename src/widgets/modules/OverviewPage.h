// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "core/modules/OpenCards.h"
#include "widgets/modules/ModuleCard.h"
#include "widgets/modules/ModuleFold.h"
#include "widgets/room/RoomCard.h"
#include "widgets/bodies/SympathyGraph.h"

// The page one plays from: the modules side by side, each foldable into a column, then who listens to whom and the room.
class OverviewPage final : public juce::Component, private FrameClock::Listener
{
public:
	explicit OverviewPage(UiContext &context);
	~OverviewPage() override;
	void resized() override;

private:
	void frame(double elapsedSeconds) override;
	void unfold(int module);
	void lay();

	UiContext &ui;
	instrument::OpenCards open;
	unsigned shown = 0; // one bit for each card that is open
	std::vector<std::unique_ptr<ModuleCard>> cards;
	std::vector<std::unique_ptr<ModuleFold>> folds;
	SympathyGraph sympathy;
	RoomCard room;
};

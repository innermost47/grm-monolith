// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "../core/OpenCards.h"
#include "ModuleCard.h"
#include "ModuleFold.h"
#include "RoomCard.h"
#include "SympathyGraph.h"

// The page one plays from: the modules side by side, those that are off folded into a column, then who listens to whom and the room.
class OverviewPage final : public juce::Component, private FrameClock::Listener
{
public:
	explicit OverviewPage(UiContext &context);
	~OverviewPage() override;
	void resized() override;

private:
	void frame(double elapsedSeconds) override;
	unsigned powered() const; // one bit for each module that is on
	void turned(int module, bool on);
	void unfold(int module);
	void lay();

	UiContext &ui;
	instrument::OpenCards open;
	unsigned shown = 0; // one bit for each card that is open
	int heard = -1;		// the version of the modules
	std::vector<std::unique_ptr<ModuleCard>> cards;
	std::vector<std::unique_ptr<ModuleFold>> folds;
	SympathyGraph sympathy;
	RoomCard room;
};

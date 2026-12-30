// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/shell/IconButton.h"
#include "widgets/room/RoomPlan.h"

// Comes closer to a plan of the room, or steps back.
class RoomZoom final : public juce::Component
{
public:
	explicit RoomZoom(RoomPlan &plan);
	void resized() override;

	static constexpr int WIDTH = 154, HEIGHT = 34;

private:
	IconButton farther, closer, modules, whole;
};

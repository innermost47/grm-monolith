// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/room/RoomZoom.h"

namespace
{
	constexpr float STEP = 1.5f;
	constexpr int GAP = 6;
}

RoomZoom::RoomZoom(RoomPlan &plan)
	: farther(ui::IconId::minus, "Farther"), closer(ui::IconId::plus, "Closer"), modules(ui::IconId::frameModules, "Frame the modules"), whole(ui::IconId::cornersOut, "The whole room")
{
	farther.onClick = [&plan] { plan.zoom(1.0f / STEP); };
	closer.onClick = [&plan] { plan.zoom(STEP); };
	modules.onClick = [&plan] { plan.frameModules(); };
	whole.onClick = [&plan] { plan.showWhole(); };
	for (auto *button : {&farther, &closer, &modules, &whole})
		addAndMakeVisible(button);
}

void RoomZoom::resized()
{
	auto area = getLocalBounds();
	for (auto *button : {&farther, &closer, &modules, &whole})
	{
		button->setBounds(area.removeFromLeft(HEIGHT));
		area.removeFromLeft(GAP);
	}
}

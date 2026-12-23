// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "HomeDemos.h"
#include "../../core/DemoSongs.h"

namespace
{
	constexpr int LINE = 92, GAP = 6;
}

HomeDemos::HomeDemos(std::function<void(const instrument::DemoSong &)> onPick)
{
	for (const auto &song : instrument::DemoSongs::all())
	{
		lines.push_back(std::make_unique<DemoLine>(song));
		lines.back()->onClick = [onPick, &song] { onPick(song); };
		addAndMakeVisible(*lines.back());
	}
}

void HomeDemos::resized()
{
	auto area = getLocalBounds();
	for (auto &line : lines)
	{
		line->setBounds(area.removeFromTop(LINE));
		area.removeFromTop(GAP);
	}
}

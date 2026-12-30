// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/home/HomeDemos.h"
#include "core/projects/DemoSongs.h"

namespace
{
	constexpr int LINE = 92, GAP = 6; // px, a line at most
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
	const int each = lines.empty() ? 0 : juce::jmin(LINE, (area.getHeight() + GAP) / static_cast<int>(lines.size()) - GAP);
	for (auto &line : lines)
	{
		line->setBounds(area.removeFromTop(each));
		area.removeFromTop(GAP);
	}
}

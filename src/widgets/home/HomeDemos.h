// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <memory>
#include <vector>
#include "widgets/home/DemoLine.h"

// The songs that come with the application, to play, to open, to take again.
class HomeDemos final : public juce::Component
{
public:
	explicit HomeDemos(std::function<void(const instrument::DemoSong &)> onPick);
	void resized() override;

private:
	std::vector<std::unique_ptr<DemoLine>> lines;
};

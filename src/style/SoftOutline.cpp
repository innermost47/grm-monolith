// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "style/SoftOutline.h"
#include <algorithm>

SoftOutline::Side SoftOutline::cut(Side side, float length)
{
	std::size_t passed = 0;
	while (passed + 2 < side.size() && side[passed].getDistanceFrom(side[passed + 1]) < length)
	{
		length -= side[passed].getDistanceFrom(side[passed + 1]);
		++passed;
	}
	side.erase(side.begin(), side.begin() + static_cast<std::ptrdiff_t>(passed));
	const float left = side[0].getDistanceFrom(side[1]);
	side[0] += (side[1] - side[0]) * (left > 0.0f ? juce::jmin(0.5f, length / left) : 0.0f);
	return side;
}

juce::Path SoftOutline::close(float corner) const
{
	juce::Path path;
	std::vector<Side> trimmed;
	for (const auto &side : sides)
	{
		auto one = cut(side, corner);
		std::reverse(one.begin(), one.end());
		one = cut(one, corner);
		std::reverse(one.begin(), one.end());
		trimmed.push_back(std::move(one));
	}
	for (std::size_t i = 0; i < trimmed.size(); ++i)
	{
		if (i == 0)
			path.startNewSubPath(trimmed[0].front());
		for (std::size_t p = 1; p < trimmed[i].size(); ++p)
			path.lineTo(trimmed[i][p]);
		path.quadraticTo(sides[i].back(), trimmed[(i + 1) % trimmed.size()].front());
	}
	path.closeSubPath();
	return path;
}

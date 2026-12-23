// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

// The keys along a width: where each one has its middle, and what stands between two of them.
class KeyScale
{
public:
	KeyScale() = default;
	KeyScale(int firstKey, std::vector<float> middlesOfKeys) : firstNote(firstKey), middles(std::move(middlesOfKeys)) {}
	static KeyScale even(int first, int last, float from, float to)
	{
		std::vector<float> middles;
		for (int note = first; note <= last; ++note)
			middles.push_back(from + (to - from) * static_cast<float>(note - first) / static_cast<float>(last - first));
		return {first, std::move(middles)};
	}

	int first() const { return firstNote; }
	int last() const { return firstNote + static_cast<int>(middles.size()) - 1; }
	bool isEmpty() const { return middles.size() < 2; }

	float place(double key) const // beyond the ends, as far as the last two keys are apart
	{
		const int before = std::clamp(static_cast<int>(std::floor(key)) - firstNote, 0, static_cast<int>(middles.size()) - 2);
		const float from = middles[static_cast<std::size_t>(before)], to = middles[static_cast<std::size_t>(before) + 1];
		return from + (to - from) * static_cast<float>(key - firstNote - before);
	}
	double keyAt(float x) const
	{
		const auto next = std::upper_bound(middles.begin(), middles.end(), x);
		const int before = std::clamp(static_cast<int>(next - middles.begin()) - 1, 0, static_cast<int>(middles.size()) - 2);
		const float from = middles[static_cast<std::size_t>(before)], to = middles[static_cast<std::size_t>(before) + 1];
		return firstNote + before + static_cast<double>((x - from) / (to - from));
	}

private:
	int firstNote = 0;
	std::vector<float> middles;
};

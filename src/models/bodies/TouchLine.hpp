// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>

namespace ui
{
	// Where a hand can play a drawing: a line whose two ends are those of the Strike Point's travel.
	struct TouchLine
	{
		enum class On { Body, String, Drone };

		juce::Point<float> from, to;
		On on = On::Body;
		int string = 0;	   // which one, in the order of StringsPose
		float flat = 0.0f; // of a round head seen from the side, its height over its width: `from` is its centre. 0 for a line

		juce::Point<float> at(float share) const { return from + (to - from) * share; }

		// How far along it a place is, from 0 to 1.
		float shareAt(juce::Point<float> place) const
		{
			const auto way = to - from, there = place - from;
			const float length = juce::jmax(1e-3f, way.getDistanceFromOrigin());
			const float share = flat > 0.0f ? juce::Point<float>(there.x, there.y / flat).getDistanceFromOrigin() / length : there.getDotProduct(way) / (length * length);
			return juce::jlimit(0.0f, 1.0f, share);
		}

		// The nearest place that is played, seen from there.
		juce::Point<float> nearestTo(juce::Point<float> place) const
		{
			if (flat <= 0.0f)
				return at(shareAt(place));
			const auto there = place - from;
			const float share = juce::Point<float>(there.x, there.y / flat).getDistanceFromOrigin() / juce::jmax(1e-3f, from.getDistanceFrom(to));
			return share <= 1.0f ? place : from + there / share;
		}

		// px it lies to one side, negative to the other: a hand that goes from one to the other has crossed it.
		float side(juce::Point<float> place) const
		{
			const auto way = to - from, there = place - from;
			const float off = (way.x * there.y - way.y * there.x) / juce::jmax(1e-3f, way.getDistanceFromOrigin());
			return std::abs(off) < 1e-2f ? 0.0f : off;
		}
	};
}

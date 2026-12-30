// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include <juce_audio_processors/juce_audio_processors.h>
#include "core/gestures/GestureConstants.hpp"
#include "models/gestures/GestureRoute.hpp"

namespace instrument
{
	// What one gesture moves, read from its parameters and written back. Message thread only.
	class GestureMoves
	{
	public:
		GestureMoves(juce::AudioProcessorValueTreeState &state, int module, int slot);

		GestureRoute at(int route) const;
		std::vector<int> taken() const; // the routes that move something, in their order
		int find(int module, int target) const; // the route that moves it, -1
		bool full() const { return taken().size() == static_cast<std::size_t>(gestures::ROUTES); }
		// Takes hold of it, by the whole reach of the gesture, or lets it go. False when no route is left.
		bool toggle(int module, int target);
		void drop(int route) { write(route, {own, LfoNone, 1.0}); }
		juce::String amountId(int route) const { return id(gestures::AMOUNT_ID, route); }

	private:
		juce::String id(const char *base, int route) const { return prefix + juce::String(gestures::routeId(base, route)); }
		void write(int route, const GestureRoute &wanted);

		juce::AudioProcessorValueTreeState &state;
		const int own;
		const juce::String prefix;
	};
}

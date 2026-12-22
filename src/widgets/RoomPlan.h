// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "ModulePlace.h"

// The room seen from above, around the listener: each module where its pan and its distance put it, in its halo.
// Distances are drawn on a logarithmic scale, as the ear hears them: walls look bent because they are far at their corners.
class RoomPlan final : public juce::Component, public juce::SettableTooltipClient, private FrameClock::Listener
{
public:
	// `large`: rings, distances, names; without it, a small picture for a card.
	RoomPlan(UiContext &context, bool large);
	~RoomPlan() override;

	juce::Point<float> placeOf(int module) const;
	void paint(juce::Graphics &g) override;
	void resized() override { measure(); }
	void mouseMove(const juce::MouseEvent &e) override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;
	std::function<void(int)> onSelect;

private:
	struct Source
	{
		std::atomic<float> *pan, *distance;
		float shownPan = -9.0f, shownDistance = -1.0f;
		bool lit = false;
	};
	void frame(double elapsedSeconds) override;
	void measure(); // the walls and the scale, for the size of the room
	juce::Point<float> at(double distance, double azimuth) const;
	int moduleAt(juce::Point<float> position) const;

	UiContext &ui;
	const bool large;
	std::vector<Source> sources;
	std::vector<std::unique_ptr<ModulePlace>> places;
	std::atomic<float> *size;
	float shownSize = -1.0f, scale = 1.0f;
	juce::Point<float> listener;
	juce::Path walls, wallLine;
	int pulled = -1;
	double waited = 0.0;
};

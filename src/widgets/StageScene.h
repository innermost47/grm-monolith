// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "ModulePlace.h"
#include "MusicianView.h"

// The players where they stand in the room, seen by the listener: near ones large and low, far ones small against the wall.
class StageScene final : public juce::Component, public juce::SettableTooltipClient, private FrameClock::Listener
{
public:
	explicit StageScene(UiContext &context);
	~StageScene() override;
	void paint(juce::Graphics &g) override;
	void resized() override;
	void mouseMove(const juce::MouseEvent &e) override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;
	std::function<void(int)> onSelect;

private:
	void frame(double elapsedSeconds) override;
	double depth(double metres) const; // 0 at the listener, 1 as far as a source goes
	juce::Point<float> feet(double azimuth, double depth) const;
	int moduleAt(juce::Point<float> position) const; // the nearest one drawn there

	UiContext &ui;
	std::vector<std::unique_ptr<ModulePlace>> places;
	std::vector<std::unique_ptr<MusicianView>> players;
	std::vector<double> shown;
	int pulled = -1, selected = -1;
	juce::Point<float> grip;
};

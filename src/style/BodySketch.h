// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <vector>
#include <JuceHeader.h>
#include "../models/BodyHandle.hpp"
#include "../models/BodyPose.hpp"
#include "SketchShapes.h"

// The drawing of a body, made of its matter and of its measures: what is seen is what the knobs say. It is drawn on a sheet
// of WIDTH by HEIGHT and fitted in any place.
class BodySketch
{
public:
	enum class Family { Metal, Glass, Wood, Skin, Plain };

	explicit BodySketch(const ui::BodyPose &pose);

	void paint(juce::Graphics &g, juce::Rectangle<float> area) const;
	const std::vector<ui::BodyHandle> &getHandles() const { return handles; }
	static juce::AffineTransform placedIn(juce::Rectangle<float> area);

	static constexpr float WIDTH = 270.0f, HEIGHT = 168.0f;

	// What the drawings (see bodies/) are written with.
	void fill(juce::Path path, float alpha) { fill(std::move(path), alpha, matter); }
	void fill(juce::Path path, float alpha, juce::Colour colour) { strokes.push_back({std::move(path), colour.withAlpha(alpha), 0.0f}); }
	void line(juce::Path path, float width, float alpha) { line(std::move(path), width, alpha, pose.colour); }
	void line(juce::Path path, float width, float alpha, juce::Colour colour) { strokes.push_back({std::move(path), colour.withAlpha(alpha), width}); }
	void grain(const std::function<juce::Path(float)> &across); // the veins or the shine of the matter, from -1 to 1 across it
	void hold(juce::Point<float> at, const char *across, float acrossSpan, const char *along, float alongSpan);
	void ear(float x, float y, float to, float span); // where the body is listened to

	const ui::BodyPose pose;
	const juce::Colour matter;
	const Family family; // of the matter

private:
	struct Stroke
	{
		juce::Path path;
		juce::Colour colour;
		float width; // 0: filled
	};

	std::vector<Stroke> strokes;
	std::vector<ui::BodyHandle> handles;
};

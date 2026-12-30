// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <vector>
#include <JuceHeader.h>
#include "models/bodies/BodyHandle.hpp"
#include "models/bodies/BodyPose.hpp"
#include "models/bodies/TouchLine.hpp"
#include "style/SketchShapes.h"

// The drawing of a body, made of its matter and of its measures: what is seen is what the knobs say. It is drawn on a sheet
// and fitted in any place.
class BodySketch
{
public:
	enum class Family { Metal, Glass, Wood, Skin, Plain };

	// An instrument turns its sheet with the room it has: lying in a card, upright over its section in a tall place, both side
	// by side in a square one. Any other body keeps the first.
	enum class Layout { Lying, Pair, Tall };

	BodySketch(const ui::BodyPose &pose, juce::Rectangle<float> place);

	void paint(juce::Graphics &g) const;
	const std::vector<ui::BodyHandle> &getHandles() const { return handles; }
	const std::vector<ui::TouchLine> &getLines() const { return lines; } // where a hand plays it
	const juce::AffineTransform &placed() const { return fitted; } // from the sheet to the place

	// What the drawings (see bodies/) are written with.
	void fill(juce::Path path, float alpha) { fill(std::move(path), alpha, matter); }
	void fill(juce::Path path, float alpha, juce::Colour colour) { fill(std::move(path), juce::FillType(colour.withAlpha(alpha))); }
	void fill(juce::Path path, juce::FillType ink) { strokes.push_back({std::move(path), std::move(ink), 0.0f}); }
	void line(juce::Path path, float width, float alpha) { line(std::move(path), width, alpha, pose.colour); }
	void line(juce::Path path, float width, float alpha, juce::Colour colour) { strokes.push_back({std::move(path), juce::FillType(colour.withAlpha(alpha)), width}); }
	void grain(const std::function<juce::Path(float)> &across); // the veins or the shine of the matter, from -1 to 1 across it
	void hold(juce::Point<float> at, const char *across, float acrossSpan, const char *along, float alongSpan);
	void pull(juce::Point<float> at, juce::Point<float> way, const char *knob); // one knob, `way` taking it through its whole travel
	void play(ui::TouchLine line) { lines.push_back(line); }
	void ear(float x, float y, float to, float span); // where the body is listened to
	void ear(juce::Point<float> at, juce::Point<float> thread, juce::Point<float> to); // the same without its handle

	static juce::Colour colourOf(int material); // MaterialId, as the eye sees it

	const ui::BodyPose pose;
	const juce::Colour matter;
	const Family family; // of the matter
	const Layout layout;

private:
	struct Stroke
	{
		juce::Path path;
		juce::FillType ink;
		float width; // 0: filled
	};
	static Layout layoutOf(const ui::BodyPose &pose, juce::Rectangle<float> place);

	juce::AffineTransform fitted;
	std::vector<Stroke> strokes;
	std::vector<ui::BodyHandle> handles;
	std::vector<ui::TouchLine> lines;
};

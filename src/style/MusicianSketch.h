// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include <JuceHeader.h>
#include "../models/MusicianPose.hpp"

// A player seated cross-legged in their robe, with what they play: brush lines over soft shapes, in the colour of their
// module. The chest swells under the cloth with the air it holds. Drawn on a sheet of WIDTH by HEIGHT, fitted in any place.
class MusicianSketch
{
public:
	explicit MusicianSketch(const ui::MusicianPose &pose) : pose(pose) {}
	void paint(juce::Graphics &g, juce::Rectangle<float> area) const;

	static constexpr float WIDTH = 440.0f, HEIGHT = 480.0f;
	static juce::AffineTransform placedIn(juce::Rectangle<float> area);
	static juce::Rectangle<float> head() { return {168.0f, 74.0f, 104.0f, 104.0f}; } // its halo, on the sheet

	// The hands, and how each arm bends. The drawings of held/ say them.
	struct Hands
	{
		juce::Point<float> left, right; // as seen by who looks
		juce::Point<float> leftElbow{118.0f, 300.0f}, rightElbow{322.0f, 300.0f};
	};

	// What the drawings are written with.
	class Brush
	{
	public:
		Brush(juce::Graphics &graphics, const juce::AffineTransform &transform, juce::Colour colour) : g(graphics), place(transform), base(colour) {}
		void shape(const juce::Path &path, float light, float alpha = 1.0f);			// 0 dark, 1 light
		void shaded(const juce::Path &path, float top, float bottom);					// lighter at one end
		void stroke(const std::vector<juce::Point<float>> &through, float width, float light = 0.85f, float alpha = 1.0f); // a brush line, curved through its points
		void ring(juce::Rectangle<float> oval, float width, float light, float alpha = 1.0f);
		juce::Colour tint(float light) const;

	private:
		juce::Graphics &g;
		const juce::AffineTransform place;
		const juce::Colour base;
	};

	// A smooth line through points, for shapes and strokes.
	static std::vector<juce::Point<float>> curve(const std::vector<juce::Point<float>> &through, bool closed = false);
	static juce::Path blob(const std::vector<juce::Point<float>> &through); // a closed soft shape

private:
	void robe(Brush &brush) const;
	void face(Brush &brush) const;
	void arm(Brush &brush, juce::Point<float> shoulder, juce::Point<float> elbow, juce::Point<float> hand) const;

	const ui::MusicianPose pose;
};

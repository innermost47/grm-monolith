// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <memory>
#include "core/room/keys/RoomKeyPen.h"
#include "widgets/keys/KeyScale.h"
#include "widgets/knobs/ParamWatch.h"
#include "widgets/shell/UiContext.h"

// How far each module stands for each key, a curve each: the farther, the higher. The mouse draws that of the chosen module.
class RoomKeyView final : public juce::Component, public juce::SettableTooltipClient, private FrameClock::Listener
{
public:
	explicit RoomKeyView(UiContext &context);
	~RoomKeyView() override;

	// Lines the keys up with those of a keyboard under it. Without it, all those of MIDI are evenly spread.
	void lineUp(KeyScale keys);
	juce::Point<float> at(int module, double key) const; // of its curve

	void paint(juce::Graphics &g) override;
	void resized() override;
	void enablementChanged() override;
	void mouseMove(const juce::MouseEvent &e) override;
	void mouseExit(const juce::MouseEvent &e) override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;
	void mouseDoubleClick(const juce::MouseEvent &e) override; // its zone again

	static constexpr int HEIGHT = 56;

private:
	struct Spot
	{
		double key = 0.0, height = 0.0;
	};
	void frame(double elapsedSeconds) override;
	void measure();
	void lift(); // the pen
	juce::Rectangle<float> plot() const;
	Spot spotAt(juce::Point<float> position) const;
	juce::String distanceAt(int module, double height) const;

	UiContext &ui;
	KeyScale scale;
	bool linedUp = false;
	ParamWatch moved;
	std::array<instrument::RoomKeyShape, instrument::NUM_MODULES> shapes;
	std::array<juce::Path, instrument::NUM_MODULES> strokes;
	float notes[instrument::NUM_MODULES][instrument::RENDER_VOICES];
	std::unique_ptr<instrument::RoomKeyPen> pen;
	Spot last;
	int shownModule = -1;
	double probe = -1.0; // the key under the mouse
};

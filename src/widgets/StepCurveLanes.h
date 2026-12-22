// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <array>
#include <functional>
#include <optional>
#include <vector>
#include "../core/EditHistory.h"
#include "../core/StepCurves.h"
#include "../models/ControlView.hpp"
#include "../models/SequencerData.h"
#include "../models/ui.hpp"

// The four curves of a track, one bar per step: the velocity, and three on knobs picked from a menu. A drag draws
// across the steps; a right click brings a step back to the knob's own setting.
class StepCurveLanes : public juce::Component, public juce::SettableTooltipClient
{
public:
	using ControlOf = std::function<instrument::ControlView(int track, int target)>;
	static constexpr int LANES = 1 + instrument::SEQ_CURVES;

	// Shows the steps `shown` of the edited pattern; `step` is the one being edited.
	StepCurveLanes(instrument::SequencerData &data, instrument::EditHistory &history, ControlOf controls, int track, int step,
		juce::Range<int> shown, juce::Colour accent);

	void paint(juce::Graphics &g) override;
	void resized() override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;

private:
	struct Reading
	{
		std::array<float, LANES> share{};
		bool gate = false;
		bool operator==(const Reading &o) const { return share == o.share && gate == o.gate; }
	};

	void fillMenus();
	void refresh();
	Reading read(int step) const;
	bool aimed(int lane) const { return lane == 0 || targets[static_cast<size_t>(lane - 1)] != instrument::LfoNone; }
	juce::Rectangle<float> laneBounds(int lane) const;
	juce::Rectangle<float> barBounds(int lane, int step) const;
	void draw(juce::Point<float> from, juce::Point<float> to, bool reset);
	void write(int step, float share);

	instrument::SequencerData &data;
	instrument::EditHistory &edits;
	const ControlOf controlOf;
	const int track, current;
	const juce::Range<int> steps;
	const juce::Colour accent;
	juce::Label velocity;
	std::array<juce::ComboBox, instrument::SEQ_CURVES> menus;
	std::array<int, instrument::SEQ_CURVES> targets{};
	std::vector<Reading> shown;
	int drawing = -1; // the lane under the drag
	juce::Point<float> pen;
	const ui::Palette &palette = ui::palette();
	ui::Dimensions dimensions;
	ui::Opacity opacity;
	juce::VBlankAttachment vblankAttachment;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StepCurveLanes)
};

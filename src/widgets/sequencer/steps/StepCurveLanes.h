// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <array>
#include <functional>
#include <optional>
#include <vector>
#include "core/sequencer/EditHistory.h"
#include "core/gestures/StepCurves.h"
#include "models/modules/ControlView.hpp"
#include "models/sequencer/SequencerData.h"
#include "models/window/ui.hpp"
#include "widgets/sequencer/steps/StepHand.h"

// The curves of a track, one bar per step: how hard, where and with what it strikes, then three on knobs picked from a menu.
// A drag draws across the steps; a right click brings a step back to the setting of its module.
class StepCurveLanes : public juce::Component, public juce::SettableTooltipClient
{
public:
	using ControlOf = std::function<instrument::ControlView(int track, int target)>;
	enum Own { Velocity, Strike, Hardness, OWN }; // what every step has; the knobs come after
	static constexpr int LANES = OWN + instrument::SEQ_CURVES;

	// Shows the steps `shown` of the edited scene; `step` is the one being edited, or none (-1).
	StepCurveLanes(UiContext &context, ControlOf controls, int track, int step, juce::Range<int> shown, juce::Colour accent);

	void showSteps(juce::Range<int> visible);
	void setPlaying(int step);
	void setColumns(float from, float to); // px: the steps stand there, under those of their lane
	juce::Rectangle<float> barBounds(int lane, int step) const;

	void paint(juce::Graphics &g) override;
	void resized() override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;

private:
	struct Reading
	{
		std::array<float, LANES> share{};
		bool gate = false, follows[OWN]{}; // the setting of the module
		bool operator==(const Reading &o) const { return share == o.share && gate == o.gate && follows[Strike] == o.follows[Strike] && follows[Hardness] == o.follows[Hardness]; }
	};

	void fillMenus();
	void refresh();
	Reading read(int step) const;
	bool aimed(int lane) const { return heard[static_cast<size_t>(lane)]; } // at a knob one can hear
	juce::Rectangle<float> laneBounds(int lane) const;
	void draw(juce::Point<float> from, juce::Point<float> to, bool reset);
	void write(int step, float share);
	void giveBack(int step);

	instrument::SequencerData &data;
	instrument::EditHistory &edits;
	const ControlOf controlOf;
	const int track, current;
	const StepHand hand;
	juce::Range<int> steps;
	const juce::Colour accent;
	std::array<juce::Label, OWN> names;
	std::array<bool, LANES> heard{};
	float columnsFrom = -1.0f, columnsTo = -1.0f; // px, where they were asked for
	int playing = -1;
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

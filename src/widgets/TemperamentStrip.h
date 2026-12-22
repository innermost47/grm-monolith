// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <memory>
#include "MixerKnob.h"
#include "../core/TemperamentConstants.hpp"
#include "../core/Tuning.h"
#include "../models/ui.hpp"
#include "../style/Theme.hpp"

// The twelve notes of the scale from B down to C, each with its knob in commas, equal temperament at the centre.
class TemperamentStrip final : public juce::Component
{
public:
	static constexpr int WIDTH = 42;

	TemperamentStrip(juce::AudioProcessorValueTreeState &apvts, const std::function<void(const juce::String &, juce::Component *)> &rightClick)
	{
		using namespace instrument;
		for (int i = 0; i < OCTAVE_SEMITONES; ++i)
		{
			const juce::String name(Tuning::pitchClassName(i)), id(temperament::commaId(i));
			auto &knob = knobs[static_cast<size_t>(i)];
			knob = std::make_unique<MixerKnob>(apvts, id, name, juce::Colour(name.endsWithChar('#') ? palette.goldLight : palette.gold));
			auto &slider = knob->getSlider();
			slider.textFromValueFunction = [name](double commas)
			{
				return name + "  " + (commas > 0.0 ? "+" : "") + juce::String(commas, 1) + " commas, "
					+ juce::String(juce::roundToInt(commas * temperament::COMMA_SEMITONES * 100.0)) + " cents";
			};
			slider.setPopupDisplayEnabled(true, true, nullptr);
			slider.setTooltip("Tune every " + name + " in commas (22.6 cents). Double-click for equal temperament.");
			slider.setDoubleClickReturnValue(true, 0.0);
			slider.addMouseListener(this, false);
			addAndMakeVisible(*knob);
		}
		onRightClick = rightClick;
	}

	void paint(juce::Graphics &g) override
	{
		auto bounds = getLocalBounds().toFloat();
		ui::drawPanelFrame(g, bounds);
		const auto header = bounds.removeFromTop(HEADER);
		g.setColour(juce::Colour(palette.charcoalDark));
		g.fillRoundedRectangle(header.reduced(1.0f), 3.0f);
		g.setColour(juce::Colour(palette.gold));
		g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
		g.drawText("TUNE", header, juce::Justification::centred);
	}

	void resized() override
	{
		const auto area = getLocalBounds().withTrimmedTop(HEADER).reduced(1, 2);
		for (int i = 0; i < instrument::OCTAVE_SEMITONES; ++i)
		{
			const auto edge = [&](int row) { return area.getY() + area.getHeight() * row / instrument::OCTAVE_SEMITONES; };
			const int row = instrument::OCTAVE_SEMITONES - 1 - i;
			knobs[static_cast<size_t>(i)]->setBounds(juce::Rectangle<int>::leftTopRightBottom(area.getX(), edge(row), area.getRight(), edge(row + 1))
				.withSizeKeepingCentre(area.getWidth(), MixerKnob::PREFERRED_HEIGHT));
		}
	}

	void mouseDown(const juce::MouseEvent &event) override
	{
		if (event.mods.isPopupMenu())
			for (auto &knob : knobs)
				if (event.eventComponent == &knob->getSlider())
					onRightClick(knob->getParameterId(), event.eventComponent);
	}

	const std::array<std::unique_ptr<MixerKnob>, instrument::OCTAVE_SEMITONES> &all() const { return knobs; }

private:
	static constexpr int HEADER = 20;
	const ui::Palette palette;
	std::array<std::unique_ptr<MixerKnob>, instrument::OCTAVE_SEMITONES> knobs;
	std::function<void(const juce::String &, juce::Component *)> onRightClick;
};

// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "TuningColumn.h"
#include "../core/TemperamentConstants.hpp"
#include "../core/Tuning.h"
#include "../models/ui.hpp"
#include "ParamControl.h"

namespace { constexpr int HEADER = 36; }

class TuningColumn::Key final : public ParamControl
{
public:
	Key(UiContext &context, int pitchClass)
		: ParamControl(context, juce::String(instrument::temperament::commaId(pitchClass)), juce::Colour(ui::palette().gold)), note(instrument::Tuning::pitchClassName(pitchClass)), link(context.state, getParameterId(), slider)
	{
		slider.setName(getParameterId());
		slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
		slider.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
		slider.setAlpha(0.0f);
		slider.textFromValueFunction = [name = note](double commas)
		{
			return name + "  " + (commas > 0.0 ? "+" : "") + juce::String(commas, 1) + " commas, " +
				juce::String(juce::roundToInt(commas * instrument::temperament::COMMA_SEMITONES * 100.0)) + " cents";
		};
		slider.setPopupDisplayEnabled(true, true, nullptr);
		slider.setDoubleClickReturnValue(true, 0.0);
		slider.onValueChange = [this] { repaint(); };
		addAndMakeVisible(slider);
		adopt(slider);
		slider.setTooltip("Tune every " + note + " in commas (22.6 cents). Double-click for equal temperament.");
	}
	void resized() override { slider.setBounds(getLocalBounds()); }
	void paint(juce::Graphics &g) override
	{
		const auto &p = ui::palette();
		const bool black = note.endsWithChar('#');
		const auto key = getLocalBounds().toFloat().reduced(0.0f, 1.0f);
		g.setColour(juce::Colour(black ? p.obsidian : p.charcoalLight));
		g.fillRoundedRectangle(key, 9.0f);
		const float middle = parameter.convertTo0to1(0.0f), away = parameter.getValue() - middle;
		if (std::abs(away) > 1e-4f)
		{
			const float zero = key.getX() + key.getWidth() * middle, to = zero + key.getWidth() * away;
			juce::Path shape;
			shape.addRoundedRectangle(key, 9.0f);
			juce::Graphics::ScopedSaveState saved(g);
			g.reduceClipRegion(shape);
			g.setColour(accent.withAlpha(0.55f));
			g.fillRect(juce::Rectangle<float>::leftTopRightBottom(juce::jmin(zero, to), key.getY(), juce::jmax(zero, to), key.getBottom()));
		}
		g.setColour(juce::Colour(isBeingLearned() ? p.amber : black ? p.mediumGrey : p.warmWhite));
		g.setFont(juce::FontOptions(ui::Typography{}.regular, juce::Font::bold));
		g.drawText(isBeingLearned() ? juce::String("CC?") : note, key, juce::Justification::centred);
	}

private:
	juce::Rectangle<int> captionBounds() const override { return {}; }
	const juce::String note;
	juce::Slider slider;
	juce::AudioProcessorValueTreeState::SliderAttachment link;
};

TuningColumn::TuningColumn(UiContext &context)
{
	setName("Tuning");
	for (int i = 0; i < instrument::OCTAVE_SEMITONES; ++i)
	{
		keys.push_back(std::make_unique<Key>(context, i));
		addAndMakeVisible(*keys.back());
	}
}

TuningColumn::~TuningColumn() = default;

void TuningColumn::paint(juce::Graphics &g)
{
	ui::drawPanelFrame(g, getLocalBounds().toFloat());
	g.setColour(juce::Colour(ui::palette().gold));
	g.setFont(juce::FontOptions(ui::Typography{}.regular, juce::Font::bold));
	g.drawText("Tuning", getLocalBounds().withHeight(HEADER), juce::Justification::centred);
}

void TuningColumn::resized()
{
	const auto area = getLocalBounds().withTrimmedTop(HEADER).reduced(7, 0).withTrimmedBottom(9);
	const int count = static_cast<int>(keys.size());
	for (int i = 0; i < count; ++i)
	{
		const int row = count - 1 - i; // the low notes at the bottom
		keys[static_cast<std::size_t>(i)]->setBounds(juce::Rectangle<int>::leftTopRightBottom(area.getX(), area.getY() + area.getHeight() * row / count, area.getRight(), area.getY() + area.getHeight() * (row + 1) / count));
	}
}

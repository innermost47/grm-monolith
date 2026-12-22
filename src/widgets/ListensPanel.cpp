// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "ListensPanel.h"
#include "../core/ParameterRegistry.h"

class ListensPanel::Tie final : public ParamControl
{
public:
	Tie(UiContext &context, int from, int to)
		: ParamControl(context, instrument::ParameterRegistry::couplingId(from, to), ui::moduleColour(to)), other(to), link(context.state, getParameterId(), slider)
	{
		slider.setName(getParameterId());
		slider.setSliderStyle(juce::Slider::LinearHorizontal);
		slider.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
		slider.setAlpha(0.0f);
		slider.setDoubleClickReturnValue(true, 0.0);
		slider.onValueChange = [this] { repaint(); };
		addAndMakeVisible(slider);
		adopt(slider);
	}
	void resized() override { slider.setBounds(getLocalBounds().withTrimmedLeft(70).withTrimmedRight(48)); }
	void paint(juce::Graphics &g) override
	{
		const auto &p = ui::palette();
		const auto bar = slider.getBounds().toFloat().withSizeKeepingCentre(static_cast<float>(slider.getWidth()), 22.0f);
		g.setFont(juce::FontOptions(ui::Typography{}.regular));
		g.setColour(ui::moduleInk(other));
		g.drawText(instrument::MODULE_NAMES[other], getLocalBounds().withWidth(68), juce::Justification::centredLeft);
		g.setColour(juce::Colour(p.obsidian));
		g.fillRoundedRectangle(bar, 11.0f);
		const float value = parameter.getValue();
		if (value > 0.0f)
		{
			g.setColour(accent);
			g.fillRoundedRectangle(bar.reduced(3.0f).withWidth(juce::jmax(16.0f, (bar.getWidth() - 6.0f) * value)), 8.0f);
		}
		g.setColour(juce::Colour(isBeingLearned() ? p.amber : p.warmWhite));
		g.drawText(isBeingLearned() ? "CC?" : juce::String(juce::roundToInt(100.0f * value)) + " %", getLocalBounds().removeFromRight(46), juce::Justification::centredRight);
	}

private:
	juce::Rectangle<int> captionBounds() const override { return {}; }
	const int other;
	juce::Slider slider;
	juce::AudioProcessorValueTreeState::SliderAttachment link;
};

ListensPanel::ListensPanel(UiContext &context, int module)
{
	title.setText("Shakes, and is shaken by", juce::dontSendNotification);
	title.setColour(juce::Label::textColourId, juce::Colour(ui::palette().gold));
	title.setFont(juce::FontOptions(ui::Typography{}.regular, juce::Font::bold));
	title.setBorderSize({});
	addAndMakeVisible(title);
	for (int other = 0; other < instrument::NUM_MODULES; ++other)
		if (other != module)
		{
			ties.push_back(std::make_unique<Tie>(context, module, other));
			addAndMakeVisible(*ties.back());
		}
}

ListensPanel::~ListensPanel() = default;

void ListensPanel::resized()
{
	auto area = getLocalBounds();
	title.setBounds(area.removeFromTop(28));
	for (auto &tie : ties)
		tie->setBounds(area.removeFromTop(ROW));
}

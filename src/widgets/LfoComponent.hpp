// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "../models/ui.hpp"
#include "../style/Theme.hpp"
#include <functional>

class LfoComponent : public juce::Component, public juce::AudioProcessorValueTreeState::Listener
{
public:
	LfoComponent(juce::AudioProcessorValueTreeState &apvts, const juce::String &prefix, const juce::String &title, juce::Colour accentColour, std::function<void(const juce::String &, juce::Component *)> rightClickCb = {})
		: cardTitle(title), cardColour(accentColour), modPrefix(prefix), apvtsRef(apvts), onRightClick(rightClickCb)
	{
		waveCombo.addItem("Sine", 1);
		waveCombo.addItem("Triangle", 2);
		waveCombo.addItem("Saw", 3);
		waveCombo.addItem("Square", 4);
		waveCombo.addItem("Chaos", 5);
		waveAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, prefix + "lfo_wave", waveCombo);
		waveCombo.addMouseListener(this, true);
		addAndMakeVisible(waveCombo);

		waveLabel.setText("LFO Wave", juce::dontSendNotification);
		waveLabel.setFont(juce::FontOptions(10.0f, juce::Font::bold));
		waveLabel.setJustificationType(juce::Justification::centredLeft);
		waveLabel.addMouseListener(this, true);
		addAndMakeVisible(waveLabel);

		targetCombo.addItem("None", 1);
		targetCombo.addItem("Tension", 2);
		targetCombo.addItem("Loss", 3);
		targetCombo.addItem("Shape Z", 4);
		targetCombo.addItem("Pickup", 5);
		targetCombo.addItem("Pitch", 6);
		targetCombo.addItem("Body Size", 7);
		targetCombo.addItem("Shape X", 8);
		targetCombo.addItem("Shape Y", 9);
		targetCombo.addItem("In Position", 10);
		targetCombo.addItem("Pan", 11);
		targetCombo.addItem("Strike Force", 12);
		targetAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, prefix + "lfo_target", targetCombo);
		targetCombo.addMouseListener(this, true);
		addAndMakeVisible(targetCombo);

		targetLabel.setText("LFO Target", juce::dontSendNotification);
		targetLabel.setFont(juce::FontOptions(10.0f, juce::Font::bold));
		targetLabel.setJustificationType(juce::Justification::centredLeft);
		targetLabel.addMouseListener(this, true);
		addAndMakeVisible(targetLabel);

		rateSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
		rateSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
		rateSlider.setColour(juce::Slider::rotarySliderFillColourId, cardColour);
		rateAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, prefix + "lfo_rate", rateSlider);
		rateSlider.addMouseListener(this, true);
		addAndMakeVisible(rateSlider);

		rateLabel.setText("LFO Rate", juce::dontSendNotification);
		rateLabel.setFont(juce::FontOptions(10.0f, juce::Font::bold));
		rateLabel.setJustificationType(juce::Justification::centred);
		rateLabel.addMouseListener(this, true);
		addAndMakeVisible(rateLabel);

		depthSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
		depthSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
		depthSlider.setColour(juce::Slider::rotarySliderFillColourId, cardColour);
		depthAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, prefix + "lfo_depth", depthSlider);
		depthSlider.addMouseListener(this, true);
		addAndMakeVisible(depthSlider);

		depthLabel.setText("LFO Depth", juce::dontSendNotification);
		depthLabel.setFont(juce::FontOptions(10.0f, juce::Font::bold));
		depthLabel.setJustificationType(juce::Justification::centred);
		depthLabel.addMouseListener(this, true);
		addAndMakeVisible(depthLabel);

		if (apvts.getParameter(prefix + "geom") != nullptr)
		{
			apvts.addParameterListener(prefix + "geom", this);
		}
		updateEnabledState();
	}

	~LfoComponent() override
	{
		if (apvtsRef.getParameter(modPrefix + "geom") != nullptr)
		{
			apvtsRef.removeParameterListener(modPrefix + "geom", this);
		}
	}

	void parameterChanged(const juce::String &, float) override
	{
		juce::MessageManager::callAsync([this]()
										{ updateEnabledState(); });
	}

	void updateEnabledState()
	{
		auto *param = apvtsRef.getRawParameterValue(modPrefix + "geom");
		int geom = param ? static_cast<int>(std::lround(param->load())) : 1;
		bool enabled = (geom != 0);

		waveCombo.setEnabled(enabled);
		targetCombo.setEnabled(enabled);
		rateSlider.setEnabled(enabled);
		depthSlider.setEnabled(enabled);
		waveLabel.setEnabled(enabled);
		targetLabel.setEnabled(enabled);
		rateLabel.setEnabled(enabled);
		depthLabel.setEnabled(enabled);
		repaint();
	}

	void paint(juce::Graphics &g) override
	{
		auto bounds = getLocalBounds().toFloat();
		ui::Palette palette;

		g.setColour(juce::Colour(palette.charcoalDark));
		g.fillRoundedRectangle(bounds, 4.0f);

		g.setColour(juce::Colour(palette.darkGrey).withAlpha(0.8f));
		g.drawRoundedRectangle(bounds.reduced(0.5f), 4.0f, 1.0f);

		auto headerArea = bounds.removeFromTop(18.0f);
		g.setColour(juce::Colour(palette.charcoal));
		g.fillRoundedRectangle(headerArea.reduced(1.0f), 3.0f);

		g.setColour(cardColour);
		g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
		g.drawText(cardTitle, headerArea, juce::Justification::centred);
	}

	void resized() override
	{
		auto bounds = getLocalBounds().reduced(5, 3);
		bounds.removeFromTop(18.0f);
		bounds.removeFromTop(2.0f);

		float halfW = (bounds.getWidth() - 4.0f) * 0.5f;

		auto colA = bounds.removeFromLeft(halfW);
		bounds.removeFromLeft(4.0f);

		auto waveArea = colA.removeFromTop(31.0f);
		waveLabel.setBounds(waveArea.removeFromTop(12.0f));
		waveCombo.setBounds(waveArea);

		colA.removeFromTop(2.0f);
		auto targetArea = colA.removeFromTop(31.0f);
		targetLabel.setBounds(targetArea.removeFromTop(12.0f));
		targetCombo.setBounds(targetArea);

		auto colB = bounds;
		auto rateArea = colB.removeFromTop(44.0f);
		rateLabel.setBounds(rateArea.removeFromTop(12.0f));
		rateSlider.setBounds(rateArea);

		colB.removeFromTop(2.0f);
		auto depthArea = colB.removeFromTop(44.0f);
		depthLabel.setBounds(depthArea.removeFromTop(12.0f));
		depthSlider.setBounds(depthArea);
	}

	void mouseDown(const juce::MouseEvent &e) override
	{
		if (e.mods.isPopupMenu())
		{
			juce::String paramId = "";
			juce::Component *target = nullptr;

			if (e.eventComponent == &waveCombo || e.eventComponent == &waveLabel)
			{
				paramId = modPrefix + "lfo_wave";
				target = &waveCombo;
			}
			else if (e.eventComponent == &targetCombo || e.eventComponent == &targetLabel)
			{
				paramId = modPrefix + "lfo_target";
				target = &targetCombo;
			}
			else if (e.eventComponent == &rateSlider || e.eventComponent == &rateLabel)
			{
				paramId = modPrefix + "lfo_rate";
				target = &rateSlider;
			}
			else if (e.eventComponent == &depthSlider || e.eventComponent == &depthLabel)
			{
				paramId = modPrefix + "lfo_depth";
				target = &depthSlider;
			}

			if (paramId.isNotEmpty() && onRightClick)
			{
				onRightClick(paramId, target);
			}
		}
	}

private:
	juce::String cardTitle, modPrefix;
	juce::Colour cardColour;
	juce::ComboBox waveCombo, targetCombo;
	juce::Slider rateSlider, depthSlider;
	juce::Label waveLabel, targetLabel, rateLabel, depthLabel;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> waveAttach, targetAttach;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> rateAttach, depthAttach;
	juce::AudioProcessorValueTreeState &apvtsRef;
	std::function<void(const juce::String &, juce::Component *)> onRightClick;
};
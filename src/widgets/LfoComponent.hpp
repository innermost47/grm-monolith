// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>
#include "../models/ui.hpp"
#include "../style/Theme.hpp"
#include "../core/ParameterRegistry.h"
#include "../models/ChoiceIconSet.hpp"
#include "../models/LfoTarget.hpp"
#include "IconChoiceSelector.h"
#include "ModuleControlWatcher.h"

// A module's LFO card: wave and target as rows of icons (their labels name the selection), rate and depth knobs.
class LfoComponent : public juce::Component
{
public:
	LfoComponent(juce::AudioProcessorValueTreeState &apvts, const juce::String &prefix, const juce::String &title, juce::Colour accentColour, std::function<void(const juce::String &, juce::Component *)> rightClickCb = {})
		: cardTitle(title), modPrefix(prefix), cardColour(accentColour),
		  waveSelector(apvts, prefix + "lfo_wave", accentColour), targetSelector(apvts, prefix + "lfo_target", accentColour),
		  onRightClick(rightClickCb), watcher(apvts, prefix, [this]
											  { updateEnabledState(); })
	{
		setupChoice(waveSelector, waveLabel, "Wave");
		setupChoice(targetSelector, targetLabel, "Target");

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

		updateEnabledState();
	}

	// The card follows its module: greyed with no body, each target named, drawn and dimmed as the knob it moves.
	void updateEnabledState()
	{
		const bool enabled = !watcher.bodyOff();
		refreshTargets();

		waveSelector.setEnabled(enabled);
		targetSelector.setEnabled(enabled);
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
		bounds.removeFromTop(HEADER_HEIGHT + 2);

		for (auto [selector, label] : {std::pair{&waveSelector, &waveLabel}, std::pair{&targetSelector, &targetLabel}})
		{
			label->setBounds(bounds.removeFromTop(LABEL_HEIGHT));
			selector->setBounds(bounds.removeFromTop(CHOICE_HEIGHT));
			bounds.removeFromTop(ROW_GAP);
		}

		auto rateArea = bounds.removeFromLeft((bounds.getWidth() - ROW_GAP) / 2);
		bounds.removeFromLeft(ROW_GAP);
		rateLabel.setBounds(rateArea.removeFromTop(LABEL_HEIGHT));
		rateSlider.setBounds(rateArea);
		depthLabel.setBounds(bounds.removeFromTop(LABEL_HEIGHT));
		depthSlider.setBounds(bounds);
	}

	void mouseDown(const juce::MouseEvent &e) override
	{
		if (e.mods.isPopupMenu())
		{
			juce::String paramId = "";
			juce::Component *target = nullptr;

			if (e.eventComponent == &waveSelector || e.eventComponent == &waveLabel)
			{
				paramId = modPrefix + "lfo_wave";
				target = &waveSelector;
			}
			else if (e.eventComponent == &targetSelector || e.eventComponent == &targetLabel)
			{
				paramId = modPrefix + "lfo_target";
				target = &targetSelector;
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
	static constexpr int HEADER_HEIGHT = 18;
	static constexpr int LABEL_HEIGHT = 12;
	static constexpr int CHOICE_HEIGHT = 20;
	static constexpr int ROW_GAP = 3;

	void refreshTargets()
	{
		auto targets = targetSelector.getChoices();
		for (int t = instrument::LfoNone + 1; t < static_cast<int>(targets.size()); ++t)
		{
			const auto view = watcher.view(instrument::ParameterRegistry::lfoTargetSuffix(t));
			targets[static_cast<size_t>(t)] = {juce::String(view.label), ui::targetIcon(view.meaning), view.heard};
		}
		targetSelector.setChoices(std::move(targets));
	}

	void setupChoice(IconChoiceSelector &selector, juce::Label &label, const juce::String &name)
	{
		const auto refresh = [&selector, &label, name]
		{ label.setText(selector.caption(name), juce::dontSendNotification); };
		selector.onChange = refresh;
		selector.addMouseListener(this, true);
		addAndMakeVisible(selector);

		label.setFont(juce::FontOptions(10.0f, juce::Font::bold));
		label.setJustificationType(juce::Justification::centredLeft);
		label.addMouseListener(this, true);
		addAndMakeVisible(label);
		refresh();
	}

	juce::String cardTitle, modPrefix;
	juce::Colour cardColour;
	IconChoiceSelector waveSelector, targetSelector;
	juce::Slider rateSlider, depthSlider;
	juce::Label waveLabel, targetLabel, rateLabel, depthLabel;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> rateAttach, depthAttach;
	std::function<void(const juce::String &, juce::Component *)> onRightClick;
	ModuleControlWatcher watcher;
};
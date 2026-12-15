// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>
#include <cmath>
#include "../models/ui.hpp"
#include "../style/Theme.hpp"
#include "../core/ParameterRegistry.h"
#include "../models/ChoiceIconSet.hpp"
#include "../models/LfoTarget.hpp"
#include "IconChoiceSelector.h"
#include "ModuleControlWatcher.h"

class LfoSyncButtonLookAndFeel final : public grm::CustomLookAndFeel
{
public:
	void drawButtonText(juce::Graphics &g, juce::TextButton &button,
		bool /*shouldDrawButtonAsHighlighted*/, bool /*shouldDrawButtonAsDown*/) override
	{
		auto textColour = button.findColour(button.getToggleState() ? juce::TextButton::textColourOnId
			: juce::TextButton::textColourOffId);
		if (!button.isEnabled())
			textColour = textColour.withAlpha(0.5f);
		g.setColour(textColour);
		g.setFont(juce::FontOptions(7.5f, juce::Font::bold));
		g.drawFittedText(button.getButtonText(), button.getLocalBounds(), juce::Justification::centred, 1, 0.8f);
	}

	static LfoSyncButtonLookAndFeel &getInstance()
	{
		static LfoSyncButtonLookAndFeel instance;
		return instance;
	}
};

// A module's LFO card: wave and target selectors, a free or BPM-synced rate, and modulation depth.
class LfoComponent : public juce::Component, private juce::Timer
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

		rateLabel.setText("Rate", juce::dontSendNotification);
		rateLabel.setFont(juce::FontOptions(9.0f, juce::Font::bold));
		rateLabel.setJustificationType(juce::Justification::centred);
		rateLabel.addMouseListener(this, true);
		addAndMakeVisible(rateLabel);

		syncButton.setClickingTogglesState(true);
		syncButton.setTooltip("Synchronize the LFO to the DAW tempo");
		syncButton.setColour(juce::TextButton::buttonColourId, juce::Colour(ui::Palette{}.charcoal));
		syncButton.setColour(juce::TextButton::buttonOnColourId, cardColour.withAlpha(0.35f));
		syncButton.setColour(juce::TextButton::textColourOffId, juce::Colour(ui::Palette{}.mediumGrey));
		syncButton.setColour(juce::TextButton::textColourOnId, cardColour.brighter(0.25f));
		syncButton.setLookAndFeel(&LfoSyncButtonLookAndFeel::getInstance());
		syncButton.onClick = [this] { updateRateModeVisibility(); };
		syncButton.addMouseListener(this, true);
		syncAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, prefix + "lfo_sync", syncButton);
		addAndMakeVisible(syncButton);

		rateSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
		rateSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
		rateSlider.setColour(juce::Slider::rotarySliderFillColourId, cardColour);
		rateAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, prefix + "lfo_rate", rateSlider);
		rateSlider.addMouseListener(this, true);
		addAndMakeVisible(rateSlider);

		syncRateSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
		syncRateSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
		syncRateSlider.setColour(juce::Slider::rotarySliderFillColourId, cardColour);
		syncRateSlider.setRange(0, instrument::LFO_SYNC_DIVISION_COUNT - 1, 1);
		syncRateSlider.getProperties().set(juce::Identifier("lfoSyncRate"), true);
		syncRateAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, prefix + "lfo_sync_division", syncRateSlider);
		syncRateSlider.addMouseListener(this, true);
		addAndMakeVisible(syncRateSlider);
		rateSlider.onValueChange = [this] { refreshRateText(); };
		syncRateSlider.onValueChange = [this] { refreshRateText(); };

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
		updateRateModeVisibility();
		startTimerHz(15); // follow host automation of the sync switch as well as clicks
	}

	// The card follows its module: greyed with no body, each target named, drawn and dimmed as the knob it moves.
	void updateEnabledState()
	{
		const bool enabled = !watcher.bodyOff();
		refreshTargets();

		waveSelector.setEnabled(enabled);
		targetSelector.setEnabled(enabled);
		rateSlider.setEnabled(enabled);
		syncRateSlider.setEnabled(enabled);
		syncButton.setEnabled(enabled);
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

		const int columnWidth = (bounds.getWidth() - ROW_GAP * 2) / 3;
		auto rateArea = bounds.removeFromLeft(columnWidth);
		bounds.removeFromLeft(ROW_GAP);
		auto syncArea = bounds.removeFromLeft(columnWidth);
		bounds.removeFromLeft(ROW_GAP);
		auto depthArea = bounds;
		rateLabel.setBounds(rateArea.removeFromTop(RATE_HEADER_HEIGHT));
		rateSlider.setBounds(rateArea);
		syncRateSlider.setBounds(rateArea);
		syncButton.setBounds(syncArea.withSizeKeepingCentre(SYNC_BUTTON_WIDTH, SYNC_BUTTON_HEIGHT));
		depthLabel.setBounds(depthArea.removeFromTop(LABEL_HEIGHT));
		depthSlider.setBounds(depthArea);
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
			else if (e.eventComponent == &syncButton)
			{
				paramId = modPrefix + "lfo_sync";
				target = &syncButton;
			}
			else if (e.eventComponent == &rateSlider || e.eventComponent == &syncRateSlider || e.eventComponent == &rateLabel)
			{
				const bool isSync = syncButton.getToggleState();
				paramId = modPrefix + (isSync ? "lfo_sync_division" : "lfo_rate");
				target = isSync ? static_cast<juce::Component *>(&syncRateSlider) : static_cast<juce::Component *>(&rateSlider);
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
	static constexpr int RATE_HEADER_HEIGHT = 14;
	static constexpr int SYNC_BUTTON_WIDTH = 42;
	static constexpr int SYNC_BUTTON_HEIGHT = 16;

	void refreshRateText()
	{
		const juce::String valueText = syncButton.getToggleState()
			? juce::String(instrument::lfoSyncDivisionLabel(static_cast<int>(std::lround(syncRateSlider.getValue()))))
			: juce::String(rateSlider.getValue(), 2) + " Hz";
		if (rateLabel.getText() != valueText)
			rateLabel.setText(valueText, juce::dontSendNotification);
	}

	void updateRateModeVisibility()
	{
		const bool sync = syncButton.getToggleState();
		rateSlider.setVisible(!sync);
		syncRateSlider.setVisible(sync);
		lastSyncState = sync;
		refreshRateText();
	}

	void timerCallback() override
	{
		const bool sync = syncButton.getToggleState();
		if (sync != lastSyncState)
			updateRateModeVisibility();
		else
			refreshRateText();
	}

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
	juce::Slider rateSlider, syncRateSlider, depthSlider;
	juce::Label waveLabel, targetLabel, rateLabel, depthLabel;
	juce::TextButton syncButton{"SYNC"};
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> rateAttach, syncRateAttach, depthAttach;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> syncAttach;
	std::function<void(const juce::String &, juce::Component *)> onRightClick;
	ModuleControlWatcher watcher;
	bool lastSyncState = false;
};
